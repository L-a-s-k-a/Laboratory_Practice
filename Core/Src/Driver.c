#include "Driver.h"
#include <stddef.h>

/*_________________Для начала работы с драйвером сперва необходимо сделать следующие действия:_________________________________
    1) Выбрать,с помощью чего будут реализована функция задержки.
По умолчанию в драйвере используеться функция задержки на основе аппаратного счетчика ядра Cortex (Функции DWT_Init(),delay_us(),delay_ms()).
Если в ядре,которое используеться в вашем микроконтроллере,отсутствует такой аппаратный счетчик (например Cortex M0 и M0+),то необходимо реализовать свои функции задержки.

    2) Вызвать функцию инициализации для параметров мотора Motor_Init(uint32_t steps, float c_ugol, uint32_t rpm)
steps-количество шагов на один оборот,c_ugol-угол шага (в градусах),rpm-максимальная скорость вращения (в об/мин)
(Например:Motor_Init(10000, 0.036, 3000);10000-шагов на оборот,0.036-за один шаг вал поворачивается на угол 0.036 градуса,3000-максимальное количество оборотов)
Параметры, заданные в Motor_Init, применяются к обоим таймерам.

    3) Вызвать функцию  Sync_Timer_Params1(TIM_TypeDef *TIMX, uint32_t base_freq) для первого таймера
и Sync_Timer_Params2(TIM_TypeDef *TIMX, uint32_t base_freq) для второго таймера
где TIMX-указатель на таймер,base_freq-частота тактирования таймера,на которое пользователь настроил (В Гц)
(Например:Sync_Timer_Params1(TIM2, 90000000U); Sync_Timer_Params2(TIM3, 90000000U);)
Если используется один таймер, достаточно Sync_Timer_Params1.
После этого все остальные функции сами определяют, с каким таймером работать, по указателю TIMX.
Состояние каждого таймера хранится отдельно: param_ugl[0] (первый таймер) и param_ugl[1] (второй таймер).

______________________________________________________Управление двигателем__________________________________________________________
Вращение по часовой и против часовой стрелки осуществляется через функции:

    1) Rotation_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, uint32_t f_steps, uint32_t delay_time);
Скорость двигателя задается через об/мин (переменная ob).
TIMX-указатель на таймер,
CCR_reg-указатель на регистр сравнения таймера (например &TIM1->CCR4),
f_steps-количество шагов для плавного разгона (чем больше,тем плавнее разгон),
delay_time-задержка в миллисекундах между шагами разгона.
(Например:Rotation_OB(TIM1, &TIM1->CCR4, 2500, 500, 5);) (2500 об/мин)
ВАЖНО: Функция блокирует процессор на время разгона и оставляет мотор крутиться бесконечно на заданной скорости.

    2) Rotation_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f, uint32_t f_steps, uint32_t delay_time);
Аналог Rotation_OB,но скорость задается напрямую в Герцах (f).
(Например:Rotation_GC(TIM1, &TIM1->CCR4, 10000, 500, 5)-разгон до 10000 Гц за 500 шагов)

______________________________________________________Плавная остановка двигателя______________________________________________________
    1) Motor_Smooth_Stop_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, uint32_t f_steps, uint32_t delay_time);
Плавное торможение до заданной скорости (ob-об/мин).
Если ob=0,мотор плавно остановится полностью.
f_steps-количество шагов торможения,
delay_time-задержка между шагами торможения.

    2) Motor_Smooth_Stop_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t target_f, uint32_t f_steps, uint32_t delay_time);
Аналог Motor_Smooth_Stop_OB,но целевая частота задается в Герцах.

__________________________________________________________Управление по углу_________________________________________________________
Эти функции позволяют мотору повернуться на заданный угол и автоматически остановиться.
Работают через прерывания таймера,не блокируя процессор!

    1) Rotation_UGL_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, float angle, uint32_t steps)
ob-скорость вращения (об/мин),
angle-целевой угол поворота (в градусах),
steps-количество шагов для плавного разгона/торможения.
Возвращает: 1-успешный запуск, 0-ошибка параметров (или таймер не привязан через Sync_Timer_Params).
(Например:Rotation_UGL_OB(TIM1, &TIM1->CCR4, 60, 180.0f, 500)-поворот на 180 градусов со скоростью 60 об/мин)

    2) Rotation_UGL_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f_target, float angle, uint32_t steps)
Аналог Rotation_UGL_OB,но скорость задается в Герцах.

    3) Rotation_UGL_IRQHandler(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg)
ОБЯЗАТЕЛЬНО вызывать в обработчике прерывания КАЖДОГО используемого таймера!
Эта функция считает шаги,меняет частоту (разгон/торможение) и останавливает мотор по достижении угла.
(Например в main.c:
 void TIM2_IRQHandler(void) {
     Rotation_UGL_IRQHandler(TIM2, &TIM2->CCR4);
 }
 void TIM3_IRQHandler(void) {
     Rotation_UGL_IRQHandler(TIM3, &TIM3->CCR1);
 })

ВАЖНО: После вызова Rotation_UGL_OB/GC необходимо ждать завершения движения:
while (param_ugl[0].sost_ugl_motor == 1) { }   // для первого таймера
while (param_ugl[1].sost_ugl_motor == 1) { }   // для второго таймера
или просто сделать паузу delay_ms(),но это менее точно.

______________________________________________________________________Вспомогательные функции___________________________________________________-
    - Motor_Start(TIM_TypeDef *TIMX)-запустить таймер
    - Motor_Stop(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg)-мгновенная остановка мотора
    - Calculation_Freq(TIM_TypeDef *TIMX, uint32_t freq)-расчет значения ARR для заданной частоты
    - DWT_Init()-инициализация счетчика циклов для задержек
    - delay_us(uint32_t us)-задержка в микросекундах
    - delay_ms(uint32_t ms)-задержка в миллисекундах

*/

void DWT_Init(void) {
    // 1. Разрешаем доступ к блоку трассировки и отладки
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    // 2. Обнуляем счетчик циклов
    DWT->CYCCNT = 0;

    // 3. Включаем счетчик циклов
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

 __attribute__((weak)) void delay_us(uint32_t us) {
   // Это версия по умолчанию (для Cortex-M3/M4/M7 с DWT)
     uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks) { __NOP(); }
}

 __attribute__((weak)) void delay_ms(uint32_t ms) {
     // Это версия по умолчанию
     for (uint32_t i = 0; i < ms; i++) { delay_us(1000U); }
 }

// Глобальные структуры для хранения состояния системы и параметров (по одной ячейке на каждый таймер/мотор)
Parametrs_Motor  param_m[MOTOR_COUNT];
Parametrs_Driver param_d[MOTOR_COUNT];
Parametrs_Now    param_n[MOTOR_COUNT];
Parametrs_TIM    param_t[MOTOR_COUNT];
Parametrs_UGL    param_ugl[MOTOR_COUNT];

// Таймеры, привязанные к ячейкам (заполняется в Sync_Timer_Params1 / Sync_Timer_Params2)
static TIM_TypeDef *motor_tim[MOTOR_COUNT] = { NULL, NULL };

// Поиск номера ячейки по указателю на таймер. Возвращает -1, если таймер не привязан
static int8_t Get_Index(TIM_TypeDef *TIMX) {
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        if (motor_tim[i] == TIMX) return (int8_t)i;
    }
    return -1;
}

// Внутренний расчет ARR для ячейки с номером i
static uint32_t Calc_Freq_Idx(uint32_t freq, uint8_t i) {
    if (freq == 0U) return 0xFFFFU; // защита от частоты, равной нулю
    uint32_t tick_hz = param_t[i].freq_PROC / (param_t[i].psc + 1U); // расчет реальной частоты тиков таймера
    uint32_t period = (tick_hz + freq / 2U) / freq; // расчет периода с математическим округлением до ближайшего целого
    if (period < 2U) period = 2U; // защита от ошибки, если период arr=0 или 1 (таймер может зависнуть)
    uint32_t arr = period - 1U;   // расчет значения для регистра arr (счет идет с 0)

    // Аппаратная защита: обрезаем значение, если оно не влезает в 16-битный регистр таймера (TIM1, TIM3 и т.д.)
    if (arr > 0xFFFFU) {
        arr = 0xFFFFU;
    }
    return arr;
}

// Сброс состояния одной ячейки
static void Reset_State(uint8_t i) {
    param_d[i].frequency = 0U;
    param_d[i].rpm = 0U;
    param_n[i].sost_mot = 0;        // Сброс статуса: мотор остановлен
    param_n[i].freq_now = 0;
}

void Motor_Init(uint32_t steps, float c_ugol, uint32_t rpm) {
    // в этой функции пользователь вводит параметры двигателя (одинаковые для всех моторов)
    for (uint8_t i = 0; i < MOTOR_COUNT; i++) {
        param_m[i].const_steps = steps; // количество шагов на 1 оборот
        param_m[i].const_ugol = c_ugol; // угол микрошага
        param_m[i].max_rpm = rpm;       // максимальная скорость в оборотах в минуту

        // в блоке ниже приведены параметры, необходимые для корректной работы двигателя
        Reset_State(i);
    }
}

uint32_t Calculation_Freq(TIM_TypeDef *TIMX, uint32_t freq) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return 0xFFFFU; // таймер не привязан
    return Calc_Freq_Idx(freq, (uint8_t)idx);
}

void Sync_Timer_Params1(TIM_TypeDef *TIMX, uint32_t base_freq) {
    motor_tim[0] = TIMX;
    param_t[0].freq_PROC = base_freq; // значения частоты шины
    param_t[0].psc = TIMX->PSC;       // значения PSC, которое установил пользователь
}

void Sync_Timer_Params2(TIM_TypeDef *TIMX, uint32_t base_freq) {
    motor_tim[1] = TIMX;
    param_t[1].freq_PROC = base_freq; // значения частоты шины
    param_t[1].psc = TIMX->PSC;       // значения PSC, которое установил пользователь
}

void Rotation_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f, uint32_t f_steps, uint32_t delay_time) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return; // таймер не привязан через Sync_Timer_Params
    uint8_t i = (uint8_t)idx;

    uint64_t f_max = ((uint64_t)param_m[i].max_rpm * param_m[i].const_steps) / 60U;  // расчет максимальной частоты
    if (f == 0U || f > f_max) return; // защита от ошибки, если частота, заданная пользователем, превысит максимальную или будет равна 0

    uint32_t f_start;
    if (param_n[i].sost_mot == 1) {
        // этот алгоритм выполняется, если мотор уже запущен (плавное изменение скорости)
        f_start = param_d[i].frequency;
        Acceleration(TIMX, CCR_reg, f, f_start, f_steps, delay_time);
    } else {
        // начальный разгон мотора
        param_n[i].sost_mot = 1; // инициализация флага, что мотор запущен
        f_start = 250U;
        if (f < f_start) f_start = f; // защита от ошибки, если стартовая скорость меньше безопасной f_start

        uint32_t arr = Calc_Freq_Idx(f_start, i); // расчет значения ARR для стартовой частоты
        if (arr == 0U) arr = 1U; // защита от ошибки, если arr=0

        // применение настроек CCR и ARR
        TIMX->ARR = arr;
        *CCR_reg = (arr + 1U) / 2U;

        // Запуск двигателя и последующий разгон
        Motor_Start(TIMX);
        Acceleration(TIMX, CCR_reg, f, f_start, f_steps, delay_time);
    }
}

void Rotation_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, uint32_t f_steps, uint32_t delay_time) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return;
    uint8_t i = (uint8_t)idx;

    if ((ob == 0) || ob > param_m[i].max_rpm) return; // защита от ошибки, если скорость в об/мин больше максимальной
    uint32_t f = (uint32_t)(((uint64_t)ob * param_m[i].const_steps + 30U) / 60U); // расчет частоты через количество оборотов в минуту
    Rotation_GC(TIMX, CCR_reg, f, f_steps, delay_time);
}

void Acceleration(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f, uint32_t f_st, uint32_t f_steps, uint32_t delay_time) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return;
    uint8_t i_m = (uint8_t)idx;

    uint32_t arr;
    if (f_steps == 0U) f_steps = 1U; // защита от ошибки, если шаг разгона будет равен 0 (защита от деления на ноль)
    int64_t delta = (int64_t)f - (int64_t)f_st; // расчет разницы нужной частоты и стартовой

    for (uint32_t i = 1; i <= f_steps; i++) {
        uint32_t f_current = (uint32_t)((int64_t)f_st + (delta * (int64_t)i) / (int64_t)f_steps); // плавный разгон (линейная интерполяция)
        arr = Calc_Freq_Idx(f_current, i_m); // расчет для ARR текущего значения частоты

        // изменение регистров ARR и CCR
        TIMX->ARR = arr;
        *CCR_reg = (arr + 1U) / 2U;

        // Не делаем задержку на последнем шаге, чтобы сразу выйти на целевую частоту без лишнего ожидания
        if (i < f_steps) delay_ms(delay_time);
    }
    param_n[i_m].freq_now = f;
    param_d[i_m].frequency = f;
}

void Motor_Start(TIM_TypeDef *TIMX) {
    // функция для запуска таймера и применение текущих настроек
    TIMX->EGR = (1U << 0);       // Принудительно обновляем регистры предзагрузки (бит UG)
    TIMX->CR1 |= (1U << 0);      // Включаем счетчик таймера (бит CEN)
}

void Motor_Stop(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg) {
    // остановка мотора
    TIMX->CR1 &= ~(1U << 0);     // Выключаем счетчик таймера (бит CEN)
    *CCR_reg = 0U;               // Обнуляем скважность ШИМ
    TIMX->EGR = (1U << 0);       // НОВОЕ: применяем CCR=0 из предзагрузки, пин уходит в 0
    TIMX->SR &= ~TIM_SR_UIF;     // НОВОЕ: убираем флаг обновления от этого UG
    // Сброс глобальных параметров состояния (только для этого мотора)
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return;
    Reset_State((uint8_t)idx);
}

void Motor_Smooth_Stop_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t target_f, uint32_t f_steps, uint32_t delay_time) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return;
    uint8_t i = (uint8_t)idx;

    if (f_steps == 0U) f_steps = 1U;

    // Плавно снижаем частоту от ТЕКУЩЕЙ (param_n[i].freq_now) до ЦЕЛЕВОЙ (target_f)
    // Если target_f = 0, мотор плавно остановится.
    Acceleration(TIMX, CCR_reg, target_f, param_n[i].freq_now, f_steps, delay_time);

    // Полная остановка таймера
    Motor_Stop(TIMX, CCR_reg);
}

void Motor_Smooth_Stop_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, uint32_t f_steps, uint32_t delay_time) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return;
    uint8_t i = (uint8_t)idx;

    // 1. Защита: если мотор уже стоит, тормозить нечего
    if (param_n[i].sost_mot == 0) return;

    // 2. Переводим об/мин в Гц
    uint32_t f_target_stop = (uint32_t)(((uint64_t)ob * param_m[i].const_steps + 30U) / 60U);

    // 3. Защита: если целевая частота остановки выше текущей — это не торможение, а разгон!
    if (f_target_stop >= param_n[i].freq_now) return;

    // 4. Вызываем существующую функцию плавного торможения
    // Она плавно снизит частоту от param_n[i].freq_now до f_target_stop, а потом выключит мотор
    Motor_Smooth_Stop_GC(TIMX, CCR_reg, f_target_stop, f_steps, delay_time);
}

uint8_t Rotation_UGL_GC(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t f_target, float angle, uint32_t steps) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return 0; // таймер не привязан через Sync_Timer_Params
    uint8_t i = (uint8_t)idx;

    if (f_target == 0 || steps == 0 || angle <= 0.0f) { // защита от ошибки, если переданные параметры некорректны
        return 0;
    }

    // Расчет целевого количества шагов на основе угла и угла микрошага
    param_ugl[i].steps_target = (uint32_t)(angle / param_m[i].const_ugol + 0.5f);
    if (param_ugl[i].steps_target == 0U) {
        return 0;
    }

    // Инициализация параметров для работы через прерывания
    param_ugl[i].steps = steps;
    param_ugl[i].f_target = f_target;
    param_ugl[i].steps_current = 0;
    param_ugl[i].sost_ugl_motor = 1;

    int32_t f_start = 1000U;
    param_ugl[i].f_start = f_start;

    uint32_t arr = Calc_Freq_Idx(f_start, i);  // Расчет ARR для старта
    TIMX->ARR = arr;
    *CCR_reg = (arr + 1U) / 2U;

    TIMX->DIER |= TIM_DIER_UIE;      // Разрешаем прерывание по обновлению таймера (UIE)
    TIMX->SR &= ~TIM_SR_UIF;         // Очищаем флаг прерывания перед запуском, чтобы не было ложного срабатывания

    Motor_Start(TIMX);
    return 1;
}

uint8_t Rotation_UGL_OB(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg, uint32_t ob, float angle, uint32_t steps) {
    int8_t idx = Get_Index(TIMX);
    if (idx < 0) return 0;
    uint8_t i = (uint8_t)idx;

    if (ob == 0U || ob > param_m[i].max_rpm) return 0; // Защита от некорректных оборотов
    uint32_t f = (uint32_t)(((uint64_t)ob * param_m[i].const_steps + 30U) / 60U); // Расчет частоты через об/мин
    return Rotation_UGL_GC(TIMX, CCR_reg, f, angle, steps);
}

void Rotation_UGL_IRQHandler(TIM_TypeDef *TIMX, volatile uint32_t *CCR_reg) {
    // Проверяем, что прерывание вызвано именно событием обновления
    if (TIMX->SR & TIM_SR_UIF) {
        TIMX->SR &= ~TIM_SR_UIF;         // Сбрасываем флаг прерывания

        int8_t idx = Get_Index(TIMX);
        if (idx < 0) return;             // таймер не привязан
        uint8_t i = (uint8_t)idx;

        param_ugl[i].steps_current++;    // Увеличиваем счетчик сделанных шагов

        if (param_ugl[i].steps_current >= param_ugl[i].steps_target) {
            // Мотор достиг нужного угла — останавливаем
            Motor_Stop(TIMX, CCR_reg);       // Выключаем таймер
            TIMX->DIER &= ~TIM_DIER_UIE;     // Запрещаем прерывание, чтобы таймер больше не дергал процессор
            param_ugl[i].sost_ugl_motor = 0; // Мотор свободен
            return;                          // Выходим из функции
        }

        uint32_t f_current;
        int64_t delta = (int64_t)param_ugl[i].f_target - (int64_t)param_ugl[i].f_start; // Разница между целевой и стартовой частотой

        if (param_ugl[i].steps_current <= param_ugl[i].steps) {
            // Расчет текущей частоты
            f_current = (uint32_t)((int64_t)param_ugl[i].f_start + (delta * (int64_t)param_ugl[i].steps_current) / (int64_t)param_ugl[i].steps);
        } else {
            // Если фаза разгона закончена, держим целевую частоту до самого конца
            f_current = param_ugl[i].f_target;
        }

        uint32_t arr = Calc_Freq_Idx(f_current, i); // Расчет ARR для текущей частоты
        TIMX->ARR = arr;                            // Применяем новую частоту
        *CCR_reg = (arr + 1U) / 2U;                 // Поддерживаем скважность 50%
    }
}
