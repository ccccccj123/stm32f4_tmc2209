#ifndef __TMC2209_H
#define __TMC2209_H

#include "stm32f4xx_hal.h"

/* UART 外设 */
#define TMC2209_UART            huart3

/* 从机地址（由 MS1/MS2 引脚决定） */
#define TMC2209_SLAVE_ADDR      0x00

/* 寄存器地址 */
#define TMC2209_REG_GCONF       0x00
#define TMC2209_REG_GSTAT       0x01
#define TMC2209_REG_IFCNT       0x02
#define TMC2209_REG_NODECONF    0x03
#define TMC2209_REG_IHOLD_IRUN  0x10
#define TMC2209_REG_TPOWERDOWN  0x11
#define TMC2209_REG_TSTEP       0x12
#define TMC2209_REG_TPWMTHRS    0x13
#define TMC2209_REG_VACTUAL     0x22
#define TMC2209_REG_SGTHRS      0x40
#define TMC2209_REG_SG_RESULT   0x41
#define TMC2209_REG_COOLCONF    0x42
#define TMC2209_REG_CHOPCONF    0x6C
#define TMC2209_REG_DRV_STATUS  0x6F
#define TMC2209_REG_PWMCONF     0x70

/* 写标志 */
#define TMC2209_WRITE_FLAG      0x80

/* 同步字节 */
#define TMC2209_SYNC            0x05

/* 函数声明 */
void TMC2209_Init(void);
HAL_StatusTypeDef TMC2209_WriteReg(uint8_t reg, uint32_t data);
HAL_StatusTypeDef TMC2209_ReadReg(uint8_t reg, uint32_t *data);
void TMC2209_SetCurrent(uint8_t ihold, uint8_t irun, uint8_t iholddelay);
void TMC2209_SetMicrosteps(uint16_t microsteps);
void TMC2209_EnableStealthChop(void);
void TMC2209_EnableSpreadCycle(void);
uint8_t TMC2209_CalcCRC(uint8_t *data, uint8_t len);

#endif
