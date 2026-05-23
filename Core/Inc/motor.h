#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f4xx_hal.h"
#include "main.h"

/* 引脚定义 - 与 main.h 中的 CubeMX 定义一致 */
#define MOTOR_STEP_TIM          htim2
#define MOTOR_STEP_TIM_CH       TIM_CHANNEL_1

#define MOTOR_DIR_PORT          MOTOR_DIR_GPIO_Port
#define MOTOR_DIR_PIN           MOTOR_DIR_Pin

#define MOTOR_EN_PORT           MOTOR_EN_GPIO_Port
#define MOTOR_EN_PIN            MOTOR_EN_Pin

/* 电机参数 */
#define MOTOR_STEPS_PER_REV     200     /* 每圈步数（1.8°步距角） */
#define MOTOR_MICROSTEPS        16      /* 微步数 */

/* 函数声明 */
void Motor_Init(void);
void Motor_Enable(void);
void Motor_Disable(void);
void Motor_SetDirection(uint8_t dir);
void Motor_SetSpeed(uint32_t rpm);
void Motor_Start(void);
void Motor_Stop(void);

#endif
