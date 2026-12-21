#![no_std] // Собираем прошивку без стандартной библиотеки std
#![no_main] // Отключаем обычную точку входа Rust


use core::ptr::{read_volatile, write_volatile}; // Заставляет компилятор выполнить чтение и запись по адресу регистра
use cortex_m_rt::entry;
use panic_rtt_target as _;
use rtt_target::{rprintln, rtt_init_print};
extern crate stm32f4 as _; // Подключаем таблицу векторов STM32F411

// RCC_AHB1ENR разрешает тактирование периферии.
// Приведение к *mut u32 создаёт адрес для записи 32-битного значения
const RCC_AHB1ENR: *mut u32 = 0x4002_3830 as *mut u32;

// Базовые адреса
const GPIOA_BASE: u32 = 0x4002_0000;
const GPIOB_BASE: u32 = 0x4002_0400;
const GPIOC_BASE: u32 = 0x4002_0800;

const GPIOA_MODER: *mut u32 = GPIOA_BASE as *mut u32; // Режимы выводов порта A
const GPIOB_MODER: *mut u32 = GPIOB_BASE as *mut u32; // Режимы выводов порта B.
const GPIOC_MODER: *mut u32 = GPIOC_BASE as *mut u32; // Режимы выводов порта C
const GPIOA_PUPDR: *mut u32 = (GPIOA_BASE + 0x0C) as *mut u32; // Настройки подтяжки порта A
const GPIOC_PUPDR: *mut u32 = (GPIOC_BASE + 0x0C) as *mut u32; // Настройки подтяжки порта C

// Запись в BSRR меняет выбранные выходы. Значения остальных выводов сохраняются
const GPIOA_IDR: *const u32 = (GPIOA_BASE + 0x10) as *const u32; // Уровни выводов порта A
const GPIOC_IDR: *const u32 = (GPIOC_BASE + 0x10) as *const u32; // Уровни выводов порта C
const GPIOA_BSRR: *mut u32 = (GPIOA_BASE + 0x18) as *mut u32; // Установка и сброс выходов порта A
const GPIOB_BSRR: *mut u32 = (GPIOB_BASE + 0x18) as *mut u32; // Установка и сброс выходов порта B

// В обоих массивах индекс 0 соответствует порту A, индекс 1 порту Bю
// По одному и тому же индексу можно взять регистр режима MODER или выходов BSRR
const LED_MODER: [*mut u32; 2] = [GPIOA_MODER, GPIOB_MODER];
const LED_BSRR: [*mut u32; 2] = [GPIOA_BSRR, GPIOB_BSRR];

const PORT_A: usize = 0;
const PORT_B: usize = 1;

// В каждой паре указаны индекс порта и номер вывода внутри порта
// Порядок строк задаёт нумерацию и перебор светодиодов при долгом нажатии.
const LED_PINS: [(usize, u32); 6] = [
    (PORT_B, 3), // D3
    (PORT_B, 4), // D5
    (PORT_A, 8), // D7
    (PORT_A, 9), // D8
    (PORT_B, 6), // D10``
    (PORT_A, 6), // D12
];
const LED_COUNT: usize = LED_PINS.len();

// Для каждого порта заранее собираем маску всех его светодиодов.
// В маске единица означает, что этим выводом пользуется программа
const LED_MASKS: [u32; LED_BSRR.len()] = {
    let mut masks = [0; LED_BSRR.len()];
    let mut index = 0;
    while index < LED_COUNT {
        let (port, pin) = LED_PINS[index];
        masks[port] |= 1 << pin; // Ставим единицу в позиции pin и сохраняем прежние биты.
        index += 1;
    }
    masks
};

// Кнопки 1–4
const BUTTON_COUNT: usize = 4;

// Кадр делится на 20 фаз
const PHASE_DELAY_US: u32 = 250; // Номинальная задержка одной фазы в микросекундах.
const PWM_PHASES: u16 = 20;
const PHASES_PER_BUTTON_SAMPLE: u16 = 4; // Раз в четыре фазы опрашиваем кнопки
const BLINK_HALF_PERIOD: u16 = 1_000; // Столько фаз длится светлая или тёмная половина мигания

// Уровни 0–4 соответствуют яркости 0%, 25%, 50%, 75% и 100%.
const MAX_BRIGHTNESS: u16 = 4;
const INITIAL_BRIGHTNESS: u16 = 2;
const PHASES_PER_BRIGHTNESS_STEP: u16 = PWM_PHASES / MAX_BRIGHTNESS;

// Отсчёт  одно чтение кнопки. Дребезг контактов фильтруем последовательными отсчётами.
const DEBOUNCE_SAMPLES: u16 = 20;
const LONG_PRESS_SAMPLES: u16 = 600;

// Debug позволяет вывести имя события через {:?}, PartialEq и Eq дают сравнение через ==.
// Copy позволяет копировать события как простые значения и требует Clone.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum ButtonEvent {
    None,
    Pressed,
    Released,
    Short,
    Long,
}

struct Button {
    // None - ждём отпускания после запуска
    pressed: Option<bool>,
    change_samples: u16, // Число последовательных отсчётов нового состояния.
    held_samples: u16,   // Длительность удержания после подтверждения нажатия.
}

impl Button {
    const fn new() -> Self {
        Self {
            pressed: None,
            change_samples: 0,
            held_samples: 0,
        }
    }

    // Один вызов получает один сырой отсчёт и возвращает событие, если оно уже подтверждено.
    // Длительность отслеживаем только для кнопок 3 и 4.
    fn sample(&mut self, raw_pressed: bool, track_duration: bool) -> ButtonEvent {
        let level_changed = match self.pressed {
            Some(pressed) => pressed != raw_pressed,
            None => !raw_pressed, // При запуске сначала ищем устойчивое отпускание.
        };

        if level_changed {
            self.change_samples += 1;
            if self.change_samples < DEBOUNCE_SAMPLES {
                return ButtonEvent::None;
            }

            // Уровень продержался достаточно долго, поэтому сохраняем его как подтверждённый
            self.change_samples = 0;
            let previous = self.pressed;
            self.pressed = Some(raw_pressed);

            // Первое устойчивое отпускание после запуска только задаёт начальное состояние
            if previous.is_none() {
                return ButtonEvent::None;
            }
            if raw_pressed {
                self.held_samples = 0;
                return ButtonEvent::Pressed;
            }
            // Короткое нажатие определяется при отпускании
            if track_duration && self.held_samples < LONG_PRESS_SAMPLES {
                return ButtonEvent::Short;
            }
            return ButtonEvent::Released;
        }

        // Сырой сигнал совпал с подтверждённым, поэтому обнуляем счётчик смены уровня
        // Удержание растёт до порога. Событие Long выдаётся один раз за нажатие
        self.change_samples = 0;
        if track_duration && self.pressed == Some(true) && self.held_samples < LONG_PRESS_SAMPLES {
            self.held_samples += 1;
            if self.held_samples == LONG_PRESS_SAMPLES {
                return ButtonEvent::Long;
            }
        }
        ButtonEvent::None
    }
}

struct Lights {
    enabled: bool,                // Общий переключатель света.
    brightness: [u16; LED_COUNT], // Отдельный уровень для каждого светодиода.
    selected: Option<usize>,      // None — все диоды, Some(index) — выбранный диод.
    blink_tick: u16,              // Позиция внутри периода мигания, измеряется в фазах.
}

impl Lights {
    fn new() -> Self {
        Self {
            enabled: false,
            brightness: [INITIAL_BRIGHTNESS; LED_COUNT],
            selected: None,
            blink_tick: 0,
        }
    }

    fn apply_buttons(&mut self, events: [ButtonEvent; BUTTON_COUNT]) {
        // Раскладываем события по функциям кнопок 1–4 в порядке подключения.
        let [on, off, brighter, dimmer] = events;

        if off == ButtonEvent::Pressed {
            // Отключаем свечение и сбрасываем выбор. Уровни яркости хранятся дальше.
            self.enabled = false;
            self.selected = None;
            return;
        }

        if on == ButtonEvent::Pressed {
            self.enabled = true;
            self.selected = None;
            // Уровни 0% поднимаем до 25%, чтобы кнопка включила все шесть диодов.
            for level in &mut self.brightness {
                *level = (*level).max(1);
            }
            return;
        }

        if !self.enabled {
            return;
        }

        // Перебор идёт от общего режима к первому диоду и далее. После шестого снова общий режим.
        if brighter == ButtonEvent::Long {
            self.selected = match self.selected {
                None => Some(0),
                Some(index) if index + 1 < LED_COUNT => Some(index + 1),
                Some(_) => None,
            };
            self.blink_tick = 0; // Начинаем мигание выбранного диода со светлой половины.
        }

        // Срез index..=index содержит один уровень, срез .. содержит все уровни.
        // Так обе регулировки выполняет один цикл.
        let levels = match self.selected {
            Some(index) => &mut self.brightness[index..=index],
            None => &mut self.brightness[..],
        };
        for level in levels {
            if brighter == ButtonEvent::Short {
                *level = (*level + 1).min(MAX_BRIGHTNESS);
            }
            if dimmer == ButtonEvent::Short {
                *level = level.saturating_sub(1); // На нуле вычитание оставляет ноль.
            }
        }
    }

    // Возвращаем две маски: какие выводы A и B должны быть высокими в текущей фазе.
    fn output_bits(&self, phase: u16) -> [u32; LED_BSRR.len()] {
        let mut on = [0; LED_BSRR.len()];
        if !self.enabled {
            return on;
        }

        for (index, ((port, pin), level)) in LED_PINS.into_iter().zip(self.brightness).enumerate() {
            // В тёмной половине мигания гасим именно выбранный светодиод.
            let blink_off = self.selected == Some(index) && self.blink_tick >= BLINK_HALF_PERIOD;
            // Например, для 25% уровень равен 1, поэтому светятся только фазы 0–4.
            if !blink_off && phase < level * PHASES_PER_BRIGHTNESS_STEP {
                on[port] |= 1 << pin;
            }
        }
        on
    }
}

fn set_pin_field(register: *mut u32, pin: u32, value: u32) {
    let shift = 2 * pin; // На вывод приходится два бита. Например, для pin 4 это биты 8 и 9.
    // SAFETY: вызывается только с адресами MODER и PUPDR включённых портов.
    unsafe {
        let current = read_volatile(register);
        // Очищаем старые два бита, затем вставляем value в ту же позицию.
        write_volatile(register, (current & !(0b11 << shift)) | (value << shift));
    }
}

fn configure_pins() {
    // SAFETY: RCC_AHB1ENR — выровненный 32-битный регистр STM32F411.
    unsafe {
        // Биты 0, 1 и 2 включают тактирование GPIOA, GPIOB и GPIOC.
        write_volatile(RCC_AHB1ENR, read_volatile(RCC_AHB1ENR) | 0b111);
        // Чтение даёт тактированию портов время включиться.
        let _ = read_volatile(RCC_AHB1ENR);
    }

    for (moder, pupdr, pin) in [
        (GPIOC_MODER, GPIOC_PUPDR, 1),
        (GPIOA_MODER, GPIOA_PUPDR, 4),
        (GPIOA_MODER, GPIOA_PUPDR, 0),
        (GPIOC_MODER, GPIOC_PUPDR, 13),
    ] {
        set_pin_field(moder, pin, 0b00); // Режим входа.
        set_pin_field(pupdr, pin, 0b01); // Подтяжка входа к 3,3 В.
    }
}

fn configure_leds() {
    // Сначала выставляем низкий уровень, затем переводим выводы в режим выхода.
    write_leds([0; LED_BSRR.len()]);
    for (port, pin) in LED_PINS {
        set_pin_field(LED_MODER[port], pin, 0b01);
    }
}

fn write_leds(on: [u32; LED_BSRR.len()]) {
    // В BSRR нижние 16 бит включают выводы, верхние 16 — выключают.
    for (index, register) in LED_BSRR.into_iter().enumerate() {
        let set = on[index];
        let reset = LED_MASKS[index] & !set; // Только светодиоды этого порта, которых нет в set.
        // SAFETY: LED_BSRR содержит адреса BSRR включённых портов A и B.
        unsafe { write_volatile(register, set | (reset << 16)) };
    }
}

fn read_buttons(buttons: &mut [Button; BUTTON_COUNT]) -> [ButtonEvent; BUTTON_COUNT] {
    // SAFETY: это выровненные адреса регистров IDR включённых GPIOA и GPIOC.
    let (idr_a, idr_c) = unsafe { (read_volatile(GPIOA_IDR), read_volatile(GPIOC_IDR)) };
    // Внутренняя подтяжка удерживает единицу, нажатие замыкает вход на землю.
    // Выражение idr & (1 << pin) оставляет только бит нужной кнопки.
    // Второй аргумент sample включает различение короткого и долгого нажатия.
    [
        buttons[0].sample(idr_c & (1 << 1) == 0, false), // A4 (PC1)
        buttons[1].sample(idr_a & (1 << 4) == 0, false), // A2 (PA4)
        buttons[2].sample(idr_a & (1 << 0) == 0, true),  // A0 (PA0)
        buttons[3].sample(idr_c & (1 << 13) == 0, true), // B1 (PC13)
    ]
}

fn log_buttons(events: [ButtonEvent; BUTTON_COUNT]) {
    for (index, event) in events.into_iter().enumerate() {
        // ля 3–4 только короткое и долгое нажатия.
        let show_event = if index < 2 {
            event != ButtonEvent::None
        } else {
            matches!(event, ButtonEvent::Short | ButtonEvent::Long)
        };
        if show_event {
            rprintln!("button {}: {:?}", index + 1, event);
        }
    }
}

fn helper_delay_us(us: u32) {
    // Как в v3_raw, расходуем время на два вложенных цикла с volatile-чтением.
    // По исходной оценке 4000 чтений на 1 мс, то есть 4 на 1 мкс.
    // При аргументе 250 получаем 1000 чтений. Точное время зависит от сборки и частоты ядра.
    for _ in 0..us {
        for _ in 0..4 {
            // SAFETY: указатель ссылается на выровненное значение u32.
            unsafe { read_volatile(&0u32 as *const u32) };
        }
    }
}

#[entry]
fn main() -> ! {
    rtt_init_print!();
    configure_pins();
    configure_leds();

    let mut buttons = [const { Button::new() }; BUTTON_COUNT];
    let mut lights = Lights::new();
    let mut phase = 0;

    loop {
        if phase % PHASES_PER_BUTTON_SAMPLE == 0 {
            let events = read_buttons(&mut buttons);
            log_buttons(events);
            lights.apply_buttons(events);
        }

        // Выставляем уровни на текущую фазу и удерживаем их до следующего прохода.
        write_leds(lights.output_bits(phase));
        helper_delay_us(PHASE_DELAY_US);

        // Остаток от деления возвращает фазу к нулю после 19 и повторяет цикл мигания.
        phase = (phase + 1) % PWM_PHASES;
        lights.blink_tick = (lights.blink_tick + 1) % (2 * BLINK_HALF_PERIOD);
    }
}