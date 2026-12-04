#ifndef DRIVER_H
#define DRIVER_H

#include <stdint.h>
#include "stm32f4xx_hal.h"  // Дает TIM_TypeDef и SystemCoreClock
#include "core_cm4.h"

// Максимальное количество независимо управляемых таймеров (моторов)
#define MOTOR_COUNT 2U

typedef struct {
    uint32_t freq_now;
    uint8_t  sost_mot;
} Parametrs_Now;

typedef struct {
    uint32_t const_steps;
    float    const_ugol;
    uint32_t max_rpm;
} Parametrs_Motor;

typedef struct {
    uint32_t frequency;
    uint32_t rpm;
} Parametrs_Driver;

typedef struct {
    uint32_t freq_PROC;
    uint32_t psc;
} Parametrs_TIM;

typedef struct {
    volatile uint8_t sost_ugl_motor;
    uint32_t steps_current;
    uint32_t steps_target;
    uint32_t f_target;
    uint32_t steps;
    uint32_t f_start;
} Parametrs_UGL;

// Для каждого таймера (мотора) своя ячейка массива.
// Ячейка 0 заполняется через Sync_Timer_Params1(), ячейка 1 через Sync_Timer_Params2().
extern Parametrs_Motor  param_m[MOTOR_COUNT];
extern Parametrs_Driver param_d[MOTOR_COUNT];
extern Parametrs_Now    param_n[MOTOR_COUNT];
extern Parametrs_TIM    param_t[MOTOR_COUNT];
extern Parametrs_UGL    param_ugl[MOTOR_COUNT];

void DWT_Init(void);

void Motor_Init(uint32_t steps, float c_ugol, uint32_t rpm);

// Первый таймер -> ячейка 0, второй таймер -> ячейка 1
void Sync_Timer_Params1(TIM_TypeDef *TIMX, uint32_t base_freq);
void Sync_Timer_Params2(TIM_TypeDef *TIMX, uint32_t base_freq);

uint32_t Calculation_Freq(TIM_TypeDef *TIMX, uint32_t freq);
void Rotation_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, uint32_t f_steps, uint32_t delay_time);
void Rotation_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f, uint32_t f_steps, uint32_t delay_time);
void Acceleration(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f, uint32_t f_st, uint32_t f_steps, uint32_t delay_time);
void Motor_Start(TIM_TypeDef *TIMX);
void Motor_Stop(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg);
void Motor_Smooth_Stop_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t target_f, uint32_t f_steps, uint32_t delay_time);
void Motor_Smooth_Stop_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, uint32_t f_steps, uint32_t delay_time);
uint8_t Rotation_UGL_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f_target, float angle, uint32_t steps);
uint8_t Rotation_UGL_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, float angle, uint32_t steps);
void Rotation_UGL_IRQHandler(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg);

void delay_us(uint32_t us) __attribute__((weak));
void delay_ms(uint32_t ms) __attribute__((weak));

#endif /* DRIVER_H */
