#ifndef PERIPH_H
#define PERIPH_H

#include <stdint.h>

/* --- Настройки обработчика кнопок --- */
#define BTN_DEBOUNCE_MS     30U    // Время фильтрации дребезга контактов (мс)
#define BTN_LONG_PRESS_MS   1500U  // Время удержания B1 для входа/выхода из режима «Выкл» (мс)

/* --- Светодиоды --- */
void LED_On(uint32_t pin);
void LED_Off(uint32_t pin);
void LED_Toggle(uint32_t pin);
void LED_AllOff(void);

/* --- Временные задержки --- */
void Delay_ms(uint32_t ms);

/* --- Кнопки: сырое чтение (1 = нажата прямо сейчас, 0 = отпущена) --- */
uint8_t Button_User_Raw(void);
uint8_t Button_1_Raw(void);
uint8_t Button_2_Raw(void);

/* --- Кнопки: неблокирующий обработчик и чтение событий --- */
void Buttons_Update(void);
uint8_t Button_User_ShortPress(void);  // 1 раз вернёт 1 при коротком нажатии B1
uint8_t Button_User_LongPress(void);   // 1 раз вернёт 1 при удержании B1 >= 1.5 с
uint8_t Button_1_Clicked(void);        // 1 раз вернёт 1 при нажатии BTN1
uint8_t Button_2_Clicked(void);        // 1 раз вернёт 1 при нажатии BTN2

/* --- Сервопривод --- */
void Servo_SetPulse(uint16_t pulse_us);
void Servo_SetAngle(uint8_t angle_deg);
void Servo_Release(void);

/* --- АЦП (потенциометр) --- */
uint16_t ADC_ReadRaw(uint8_t channel);
uint16_t ADC_ReadAvg(uint8_t channel, uint8_t samples);
uint32_t ADC_Map(uint16_t adc_val, uint32_t out_min, uint32_t out_max);

#endif /* PERIPH_H */