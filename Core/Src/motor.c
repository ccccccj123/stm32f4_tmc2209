#include "motor.h"

extern TIM_HandleTypeDef MOTOR_STEP_TIM;

void Motor_Init(void)
{
    /* 初始状态：禁用电机（EN=HIGH） */
    HAL_GPIO_WritePin(MOTOR_EN_PORT, MOTOR_EN_PIN, GPIO_PIN_SET);
    /* 默认方向 */
    HAL_GPIO_WritePin(MOTOR_DIR_PORT, MOTOR_DIR_PIN, GPIO_PIN_RESET);
}

void Motor_Enable(void)
{
    HAL_GPIO_WritePin(MOTOR_EN_PORT, MOTOR_EN_PIN, GPIO_PIN_RESET);
}

void Motor_Disable(void)
{
    HAL_GPIO_WritePin(MOTOR_EN_PORT, MOTOR_EN_PIN, GPIO_PIN_SET);
}

void Motor_SetDirection(uint8_t dir)
{
    HAL_GPIO_WritePin(MOTOR_DIR_PORT, MOTOR_DIR_PIN,
                      dir ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Motor_SetSpeed(uint32_t rpm)
{
    /*
     * 定时器时钟计算：
     *   APB1 = 168MHz / 4 = 42MHz
     *   TIM2 在 APB1 上，定时器时钟 = 42MHz * 2 = 84MHz
     *   PSC = 83 → 计数频率 = 84MHz / 84 = 1MHz
     *
     * STEP 频率 = RPM * (200 * 16) / 60 = RPM * 53.33 Hz
     * Period = 1MHz / STEP_freq = 1000000 * 60 / (RPM * 3200)
     *        = 18750 / RPM
     */
    if (rpm == 0) {
        Motor_Stop();
        return;
    }

    uint32_t period = 18750 / rpm;
    if (period < 10) period = 10;

    __HAL_TIM_SET_AUTORELOAD(&MOTOR_STEP_TIM, period - 1);
    __HAL_TIM_SET_COMPARE(&MOTOR_STEP_TIM, MOTOR_STEP_TIM_CH, period / 2);
}

void Motor_Start(void)
{
    Motor_Enable();
    HAL_TIM_PWM_Start(&MOTOR_STEP_TIM, MOTOR_STEP_TIM_CH);
}

void Motor_Stop(void)
{
    HAL_TIM_PWM_Stop(&MOTOR_STEP_TIM, MOTOR_STEP_TIM_CH);
}
