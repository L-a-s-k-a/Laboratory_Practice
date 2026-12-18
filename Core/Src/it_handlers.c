#include "it_handlers.h"
#include "stm32f4xx.h"

// Реальное определение счётчика миллисекунд в ОЗУ
volatile uint32_t sys_ms = 0U;

// Вызывается аппаратно каждую 1 мс при переполнении TIM6
void TIM6_DAC_IRQHandler(void) {
    if (TIM6->SR & TIM_SR_UIF) {
        TIM6->SR &= ~TIM_SR_UIF; // Сбрасываем флаг вручную
        sys_ms++;
    }
}