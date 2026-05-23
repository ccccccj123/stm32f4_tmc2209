#include "tmc2209.h"

extern UART_HandleTypeDef TMC2209_UART;

/**
 * @brief  计算 TMC2209 CRC8 校验值 (CRC8-ATM, polynomial 0x07)
 */
uint8_t TMC2209_CalcCRC(uint8_t *data, uint8_t len)
{
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        uint8_t byte = data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if ((crc >> 7) ^ (byte & 0x01)) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc = crc << 1;
            }
            byte >>= 1;
        }
    }
    return crc;
}

/**
 * @brief  发送数据前清空接收缓冲区
 */
static void TMC2209_FlushRX(void)
{
    uint8_t dummy;
    while (HAL_UART_Receive(&TMC2209_UART, &dummy, 1, 1) == HAL_OK);
}

/**
 * @brief  写 TMC2209 寄存器
 */
HAL_StatusTypeDef TMC2209_WriteReg(uint8_t reg, uint32_t data)
{
    uint8_t packet[8];
    packet[0] = TMC2209_SYNC;
    packet[1] = TMC2209_SLAVE_ADDR;
    packet[2] = reg | TMC2209_WRITE_FLAG;
    packet[3] = (data >> 24) & 0xFF;
    packet[4] = (data >> 16) & 0xFF;
    packet[5] = (data >> 8) & 0xFF;
    packet[6] = data & 0xFF;
    packet[7] = TMC2209_CalcCRC(packet, 7);

    TMC2209_FlushRX();
    return HAL_UART_Transmit(&TMC2209_UART, packet, 8, 100);
}

/**
 * @brief  读 TMC2209 寄存器
 * @note   读回复地址固定为 0xFF
 */
HAL_StatusTypeDef TMC2209_ReadReg(uint8_t reg, uint32_t *data)
{
    uint8_t request[4];
    uint8_t reply[8];

    /* 发送读请求 */
    request[0] = TMC2209_SYNC;
    request[1] = TMC2209_SLAVE_ADDR;
    request[2] = reg;  /* 读操作不加 WRITE_FLAG */
    request[3] = TMC2209_CalcCRC(request, 3);

    TMC2209_FlushRX();
    HAL_StatusTypeDef status = HAL_UART_Transmit(&TMC2209_UART, request, 4, 100);
    if (status != HAL_OK) return status;

    /* 接收回复（8字节） */
    status = HAL_UART_Receive(&TMC2209_UART, reply, 8, 200);
    if (status != HAL_OK) return status;

    /* 校验 CRC */
    uint8_t crc = TMC2209_CalcCRC(reply, 7);
    if (crc != reply[7]) return HAL_ERROR;

    /* 解析数据 */
    *data = ((uint32_t)reply[3] << 24) |
            ((uint32_t)reply[4] << 16) |
            ((uint32_t)reply[5] << 8) |
            (uint32_t)reply[6];

    return HAL_OK;
}

/**
 * @brief  设置电机电流
 */
void TMC2209_SetCurrent(uint8_t ihold, uint8_t irun, uint8_t iholddelay)
{
    uint32_t data = (uint32_t)(ihold & 0x1F) |
                    ((uint32_t)(irun & 0x1F) << 8) |
                    ((uint32_t)(iholddelay & 0x0F) << 16);
    TMC2209_WriteReg(TMC2209_REG_IHOLD_IRUN, data);
}

/**
 * @brief  设置微步数
 * @param  microsteps: 1=全步, 2,4,8,16,32,64,128,256
 *         256 = 原生256微步（最精细）
 *         所有模式均自动启用256微步插值（MicroPlyer）
 */
void TMC2209_SetMicrosteps(uint16_t microsteps)
{
    uint32_t mres;
    switch (microsteps) {
        case 256: mres = 0; break;
        case 128: mres = 1; break;
        case 64:  mres = 2; break;
        case 32:  mres = 3; break;
        case 16:  mres = 4; break;
        case 8:   mres = 5; break;
        case 4:   mres = 6; break;
        case 2:   mres = 7; break;
        case 1:   mres = 8; break;
        default:  mres = 4; break; /* 默认 1/16 */
    }

    /* 读取当前 CHOPCONF，修改 MRES 位域 */
    uint32_t chopconf;
    if (TMC2209_ReadReg(TMC2209_REG_CHOPCONF, &chopconf) == HAL_OK) {
        chopconf &= ~(0x0F << 24);
        chopconf |= (mres & 0x0F) << 24;
        TMC2209_WriteReg(TMC2209_REG_CHOPCONF, chopconf);
    }
}

/**
 * @brief  启用 StealthChop 静音模式
 * @note   GCONF bit2 en_SpreadCycle: 0=StealthChop, 1=SpreadCycle
 */
void TMC2209_EnableStealthChop(void)
{
    uint32_t gconf;
    if (TMC2209_ReadReg(TMC2209_REG_GCONF, &gconf) == HAL_OK) {
        gconf &= ~(1 << 2);  /* en_SpreadCycle = 0 -> StealthChop */
        TMC2209_WriteReg(TMC2209_REG_GCONF, gconf);
    }
}

/**
 * @brief  启用 SpreadCycle 高速模式
 * @note   GCONF bit2 en_SpreadCycle: 0=StealthChop, 1=SpreadCycle
 */
void TMC2209_EnableSpreadCycle(void)
{
    uint32_t gconf;
    if (TMC2209_ReadReg(TMC2209_REG_GCONF, &gconf) == HAL_OK) {
        gconf |= (1 << 2);   /* en_SpreadCycle = 1 -> SpreadCycle */
        TMC2209_WriteReg(TMC2209_REG_GCONF, gconf);
    }
}

/**
 * @brief  TMC2209 初始化（UART 模式）
 */
void TMC2209_Init(void)
{
    /* 等待 TMC2209 上电稳定 */
    HAL_Delay(500);

    /*
     * 关键步骤：UART模式下必须设置 pdn_disable=1
     * GCONF bit6 pdn_disable: 1=禁用PDN_UART自动掉电功能，允许UART通信
     */
    uint32_t gconf = 0;
    TMC2209_ReadReg(TMC2209_REG_GCONF, &gconf);
    gconf |= (1 << 6);  /* pdn_disable = 1 */
    gconf |= (1 << 7);  /* mstep_reg_select = 1（微步由寄存器决定，忽略MS1/MS2引脚） */
    gconf |= (1 << 8);  /* multistep_filt = 1（默认值，STEP脉冲优化） */
    TMC2209_WriteReg(TMC2209_REG_GCONF, gconf);

    /* 启用驱动（toff > 0） */
    uint32_t chopconf = 0;
    TMC2209_ReadReg(TMC2209_REG_CHOPCONF, &chopconf);
    chopconf |= (0x03 << 0);  /* toff = 3（启用驱动） */
    TMC2209_WriteReg(TMC2209_REG_CHOPCONF, chopconf);

    /* 设置电流：IHOLD=8, IRUN=20, IHOLDDELAY=1 */
    TMC2209_SetCurrent(8, 20, 1);

    /* 设置 1/16 微步 */
    TMC2209_SetMicrosteps(16);

    /* 启用 StealthChop 静音模式 */
    TMC2209_EnableStealthChop();

    /* 启用 PWM 自动缩放 */
    uint32_t pwmconf = 0;
    TMC2209_ReadReg(TMC2209_REG_PWMCONF, &pwmconf);
    pwmconf |= (1 << 18);  /* pwm_autoscale = 1 */
    TMC2209_WriteReg(TMC2209_REG_PWMCONF, pwmconf);
}
