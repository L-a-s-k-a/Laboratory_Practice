#ifndef GATE_H
#define GATE_H

#include <stdint.h>

/* --- Границы и заводские значения параметров (мс) --- */
#define GATE_OPEN_MIN_MS        1000U
#define GATE_OPEN_MAX_MS        5000U
#define GATE_OPEN_DEFAULT_MS    2000U

#define GATE_HOLD_MIN_MS        2000U
#define GATE_HOLD_MAX_MS        10000U
#define GATE_HOLD_DEFAULT_MS    4000U

#define GATE_CLOSE_MIN_MS       1000U
#define GATE_CLOSE_MAX_MS       5000U
#define GATE_CLOSE_DEFAULT_MS   2000U

/* --- Режимы работы системы --- */
typedef enum {
    MODE_AUTO = 0,      // Автоматический (Зелёный)
    MODE_MANUAL,        // Ручной (Синий)
    MODE_PASS,          // Пропускной (Оранжевый)
    MODE_CFG_OPEN,      // Настройка П1: время/скорость открытия (Красный мигает + Зелёный)
    MODE_CFG_HOLD,      // Настройка П2: время ожидания (Красный мигает + Оранжевый)
    MODE_CFG_CLOSE,     // Настройка П3: время/скорость закрытия (Красный мигает + Синий)
    MODE_OFF            // Выключено / блокировка (Красный горит)
} SystemMode_t;

/* --- Физическое состояние ворот --- */
typedef enum {
    GATE_CLOSED = 0,    // Закрыты (0°)
    GATE_WAIT_CONFIRM,  // Ожидание подтверждения BTN2 (в пропускном режиме)
    GATE_OPENING,       // Плавно открываются
    GATE_OPEN,          // Открыты (90°, в Авто/Пропускном тикает таймер ожидания)
    GATE_CLOSING,       // Плавно закрываются
    GATE_STOPPED        // Остановлены (при выключении или входе в Настройку)
} GateState_t;

/* --- Текущие настройки (вынесены в глобальную структуру для удобства отладки) --- */
typedef struct {
    uint32_t open_time_ms;
    uint32_t hold_time_ms;
    uint32_t close_time_ms;
} GateConfig_t;

extern GateConfig_t gate_cfg;

/* --- Основные функции логики ворот --- */
void Gate_Init(void);
void Gate_Update(void);
void LEDs_Update(void);

#endif /* GATE_H */