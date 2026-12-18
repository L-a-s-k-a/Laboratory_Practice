#include "init.h"
#include "it_handlers.h"
#include "periph.h"

int main(void) {
    RCC_Init();
    GPIO_Init();
    TIM6_Init();
    TIM1_Init();
    ADC1_Init();

    uint8_t test_mode = 0U;  // 0 = Зелёный, 1 = Синий, 2 = Оранжевый
    uint8_t is_off = 0U;     // 1 = система выключена (Красный)

    Servo_SetAngle(SERVO_ANGLE_CLOSED);
    LED_On(LED_GREEN_PIN);

    while (1) {
        // 1. Постоянно обновляем состояние кнопок (отрабатывает за пару микросекунд)
        Buttons_Update();

        // 2. Длинное нажатие B1 (1.5 с) -> переключение блокировки «Выкл»
        if (Button_User_LongPress()) {
            is_off = !is_off;
            LED_AllOff();

            if (is_off) {
                LED_On(LED_RED_PIN);
                Servo_Release();  // Снимаем ШИМ при выключении
            } else {
                test_mode = 0U;   // При включении возвращаемся в первый режим
                LED_On(LED_GREEN_PIN);
            }
        }

        // 3. Короткое нажатие B1 -> переключение тестового режима по кругу (если не Выкл)
        if (Button_User_ShortPress() && !is_off) {
            test_mode = (test_mode + 1U) % 3U;
            LED_AllOff();

            if (test_mode == 0U)      LED_On(LED_GREEN_PIN);
            else if (test_mode == 1U) LED_On(LED_BLUE_PIN);
            else                      LED_On(LED_ORANGE_PIN);
        }

        // 4. Клики BTN1 / BTN2 работают только когда система включена
        if (Button_1_Clicked() && !is_off) {
            Servo_SetAngle(SERVO_ANGLE_OPEN);
        }
        if (Button_2_Clicked() && !is_off) {
            Servo_SetAngle(SERVO_ANGLE_CLOSED);
        }
    }
}