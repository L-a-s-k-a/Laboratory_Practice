#![no_std]
#![no_main]

// Импорты
use core::sync::atomic::{AtomicBool, AtomicU32, Ordering::Relaxed};
use core::ptr::write_volatile;
use cortex_m::peripheral::{NVIC, syst::SystClkSource}; // ПОдключаем контроль прерываний
use cortex_m_rt::{entry, exception}; // Пдлючаем пользовательскую точку входа и функцию обработки исключений ядра
use panic_rtt_target as _;
use rtt_target::{rprintln, rtt_init_print};
use stm32f4::stm32f411::{self as pac, interrupt}; // Подключаем имена для имена для работы с прерываниями

// Глобальные переменные
const CORE_HZ: u32 = 16_000_000; // Частота HSI
const DEBOUNCE_MS: u32 = 20; // Задержка для дребезга
const HOLD_MS: u32 = 2_000; // Время для распознавания долгого нажатия
const LED_COUNT: usize = 6; // Число диодов

// Частоты
const FREQUENCY_SETS: [[u32; 3]; 3] = [[3, 10, 14], [4, 12, 17], [5, 16, 19]];
const INITIAL_FREQUENCY: u32 = FREQUENCY_SETS[0][0]; // Начальная частота 0.3 Гц

// Переменные хранения состояний между частями программы
static TICKS_MS: AtomicU32 = AtomicU32::new(0); // Начальное значение счетчика времени
static A4_PRESSED: AtomicBool = AtomicBool::new(false); // Начальное стостояние первой кнопки
static A0_PRESSED: AtomicBool = AtomicBool::new(false); // Начальное стостояние второй кнопки

// Открытые числовые переменные для чтения графиков в MCUViewer.
#[unsafe(no_mangle)]
pub static mut PLOT_LED_MASK: u32 = 0; // Битовая маска горящих диодов
#[unsafe(no_mangle)]
pub static mut PLOT_ACTIVE_COUNT: u32 = 0; // Число учавствующих диодов
#[unsafe(no_mangle)]
pub static mut PLOT_SELECTED_LED: u32 = 1; // Номер выбранного светодиода
#[unsafe(no_mangle)]
pub static mut PLOT_FREQUENCY_SET: u32 = 1; // Номер выбранного набора частот
#[unsafe(no_mangle)]
pub static mut PLOT_SELECTED_FREQUENCY_X10: u32 = INITIAL_FREQUENCY; // астоту выбранного светодиода, умноженную на 10

// Атрибут для добавления возможностей
// Clone - позволяет явно создать копию объекта
// Copy - позволяет копировать присваиванием
// Debug - позволяет форматировать значение для отладочного вывода
// PartialEq и Eq позволяют сравнивать через == и !=
#[derive(Clone, Copy, Debug, PartialEq, Eq)]

// Типы нажатий
enum Press {
    Short,
    Long,
}

struct Button {
    raw_pressed: bool, // Сырое состояние
    raw_changed_at: u32, // Начало отсчёта времени изменения сырого состояния
    pressed: bool, // Подтверждённое состояние кнопки
    pressed_at: Option<u32>, // Время начала подтвержденного нажатия
}

// Значения переменных в Button при создании
impl Button {
    const fn new() -> Self {
        Self {
            raw_pressed: false, // Сырое состояние: не нажата
            raw_changed_at: 0, // Начало отсчёта времени изменения сырого состояния
            pressed: false,  // Подтверждённое состояние: не нажата
            pressed_at: None, // Время начала нажатия пока отсутствует
        }
    }

    // Обновление состояния и времени сырого нажатия
    fn update(&mut self, raw_pressed: bool, now: u32) -> Option<Press> {
        if raw_pressed != self.raw_pressed {
            self.raw_pressed = raw_pressed;
            self.raw_changed_at = now;
        }

        // Подтверждаем состоняие осле 20 мс
        if self.pressed != raw_pressed {
            if now.wrapping_sub(self.raw_changed_at) < DEBOUNCE_MS {
                return None;
            }
            self.pressed = raw_pressed;
            if raw_pressed {
                self.pressed_at = Some(self.raw_changed_at);
                return None;
            }

            // Обработка отпускания кнопки
            let started = self.pressed_at.take()?;
            return Some(if self.raw_changed_at.wrapping_sub(started) >= HOLD_MS {
                Press::Long
            } else {
                Press::Short
            });
        }

        // Проверка на долгое нажатие
        if raw_pressed
            && self
                .pressed_at
                .is_some_and(|start| now.wrapping_sub(start) >= HOLD_MS)
        {
            self.pressed_at = None;
            return Some(Press::Long);
        }
        None
    }
}

// Атрибут для добавления возможностей
#[derive(Clone, Copy)]

struct Led {
    frequency: u32, // Частота
    switched_at: u32, // Время последнего переключения
    on: bool, // Флаг включения
}

impl Led {
    const fn new() -> Self {
        Self {
            frequency: INITIAL_FREQUENCY, // Начальная частота
            switched_at: 0, // Начальное время
            on: false, // Флаг начальный
        }
    }

    // Обработка вперезапуска мигания диода
    fn restart(&mut self, now: u32) {
        self.switched_at = now;
        self.on = true;
    }

    fn update(&mut self, now: u32) {
        // Половина периода: 500 мс / частота в Гц
        let half_period = (5_000 + self.frequency / 2) / self.frequency;
        let elapsed_halves = now.wrapping_sub(self.switched_at) / half_period;
        if elapsed_halves != 0 {
            self.on ^= elapsed_halves % 2 != 0;
            // Отсчитываем от прежней границы, чтобы небольшая задержка цикла не накапливалась.
            self.switched_at = self.switched_at.wrapping_add(elapsed_halves * half_period);
        }
    }
}

struct Garland {
    leds: [Led; LED_COUNT], // Состояние всех диодов
    active_count: usize, // Сколько диодов в работе
    selected_led: usize, // Индекс выбранного диода
    frequency_set: usize, // Индекс набора частот
}

// Начальные значения параметров
impl Garland {
    const fn new() -> Self {
        Self {
            leds: [Led::new(); LED_COUNT],
            active_count: 0,
            selected_led: 0,
            frequency_set: 0,
        }
    }

    // Обработка первой кнопки
    // Меняет состояние гирлянды
    fn apply_button1(&mut self, press: Press, now: u32) { // Тип нажатяи получаем и время
        match press {
            Press::Long => {
                if self.active_count == LED_COUNT {
                    self.active_count = 0;
                } else {
                    self.leds[self.active_count].restart(now);
                    self.active_count += 1;
                }
                rprintln!("t_ms={} active={}", now, self.active_count);
            }
            Press::Short => {
                let set = FREQUENCY_SETS[self.frequency_set];
                let led = &mut self.leds[self.selected_led];
                let next = match set.iter().position(|&frequency| frequency == led.frequency) {
                    Some(index) => (index + 1) % set.len(),
                    None => 0,
                };
                led.frequency = set[next];
                if self.selected_led < self.active_count {
                    led.restart(now);
                }
                rprintln!(
                    "t_ms={} led={} frequency={}.{} Hz",
                    now,
                    self.selected_led + 1,
                    led.frequency / 10,
                    led.frequency % 10
                );
            }
        }
    }

    // Обработка второй кнопки
    // Набор частот меняем
    fn apply_button2(&mut self, press: Press, now: u32) {
        match press {
            Press::Short => {
                let led = &mut self.leds[self.selected_led];
                let frequency_index = FREQUENCY_SETS
                    .iter()
                    .find_map(|set| set.iter().position(|&frequency| frequency == led.frequency))
                    .unwrap_or(0);
                self.frequency_set = (self.frequency_set + 1) % FREQUENCY_SETS.len();
                led.frequency = FREQUENCY_SETS[self.frequency_set][frequency_index];
                if self.selected_led < self.active_count {
                    led.restart(now);
                }
                rprintln!(
                    "t_ms={} set={} led={} frequency={}.{} Hz",
                    now,
                    self.frequency_set + 1,
                    self.selected_led + 1,
                    led.frequency / 10,
                    led.frequency % 10
                );
            }
            Press::Long => {
                self.selected_led = (self.selected_led + 1) % LED_COUNT;
                rprintln!("t_ms={} selected={}", now, self.selected_led + 1);
            }
        }
    }

    // Обновление мигающих диодов
    fn update_leds(&mut self, now: u32) -> u8 {
        let mut on = 0;
        for (index, led) in self.leds[..self.active_count].iter_mut().enumerate() {
            led.update(now);
            if led.on {
                on |= 1 << index;
            }
        }
        on
    }
}

// Настройка тактирования на МК
fn configure_clock(dp: &pac::Peripherals) {
    // Включение HSI 
    dp.RCC.cr().modify(|_, w| w.hsion().set_bit()); // Уставновили 1 в HSION
    while dp.RCC.cr().read().hsirdy().bit_is_clear() {} // Проверка готовности HSI (HSIRDY = 1 при готовности)

    // Выбор HSI как основного источника
    dp.RCC.cfgr().modify(|_, w| w.sw().hsi().hpre().div1()); // Выбор HSI как основного источника тактирования
    while !dp.RCC.cfgr().read().sws().is_hsi() {} // Проверка выбора HSI как основного источника

    // Включение таксирования GPIO
    dp.RCC.ahb1enr().modify(|_, w| { // Читаем регистр AHB1ENR
        w.gpioaen() // Включаем тактирование портов А-С
            .set_bit()
            .gpioben()
            .set_bit()
            .gpiocen()
            .set_bit()
    });
    let _ = dp.RCC.ahb1enr().read(); // Чтение для создания задержки для переферии

    dp.RCC.apb2enr().modify(|_, w| w.syscfgen().set_bit());  // Включение тактирования SYSCFG
    let _ = dp.RCC.apb2enr().read();
}

// Настройку портов ввода-вывода GPIO
fn configure_pins(dp: &pac::Peripherals) {
    write_leds(dp, 0); // Выключение диодов

    dp.GPIOA // Настройка диодов порта А на вывод
        .moder()
        .modify(|_, w| w.moder8().output().moder9().output().moder6().output());

    dp.GPIOB // Настройка диодов порта В на вывод
        .moder()
        .modify(|_, w| w.moder3().output().moder4().output().moder6().output());

    dp.GPIOC.moder().modify(|_, w| w.moder1().input()); // Настройка на ввод первой кнопки
    dp.GPIOC.pupdr().modify(|_, w| w.pupdr1().pull_up()); // Подтяжка
    dp.GPIOA.moder().modify(|_, w| w.moder0().input()); // Настройка на ввод второй кнопки
    dp.GPIOA.pupdr().modify(|_, w| w.pupdr0().pull_up()); // Подтяжка
}

// Прерывания кнопок
fn configure_button_interrupts(dp: &pac::Peripherals) {
    
    // Маршрутизаця прерываний
    dp.SYSCFG
        .exticr1() // Обращение к регистру EXTICR1
        .modify(|_, w| w.exti0().pa().exti1().pc()); // EXTI0 к GPIOA, EXTI1 к GPIOC
    
    // Настройка прерывания по нарастающему фронту
    dp.EXTI 
        .rtsr()
        .modify(|_, w| w.tr0().set_bit().tr1().set_bit()); // Разрешаем срабатывания EXTI0 и EXTI1 по нар фронту

    // Настройка прерывания по спадающему фронту
    dp.EXTI
        .ftsr()
        .modify(|_, w| w.tr0().set_bit().tr1().set_bit()); // Разрешаем срабатывания EXTI0 и EXTI1 по спад фронту

    // Очистка флагов ожидающих прерываний EXTI
    dp.EXTI.pr().write(|w| w.pr0().clear().pr1().clear());

    // Очистка ожидающих прерываний NVIC
    NVIC::unpend(pac::Interrupt::EXTI0);
    NVIC::unpend(pac::Interrupt::EXTI1);

    // Сохранение начального состояния кнопок
    A4_PRESSED.store(dp.GPIOC.idr().read().idr1().bit_is_clear(), Relaxed);
    A0_PRESSED.store(dp.GPIOA.idr().read().idr0().bit_is_clear(), Relaxed);

    // Разрешение прерываний на уровне EXTI
    dp.EXTI
        .imr()
        .modify(|_, w| w.mr0().set_bit().mr1().set_bit());

    // Разрешение прерываний на уровне NVIC
    unsafe {
        NVIC::unmask(pac::Interrupt::EXTI0);
        NVIC::unmask(pac::Interrupt::EXTI1);
    }
}

// Выбор побитовой маски для диодов
fn write_leds(dp: &pac::Peripherals, on: u8) {
    let on: u32 = u32::from(on);
    
    // Формирование маски для порта GPIOA
    let port_a = ((on & 0b001100) << 6) | ((on & 0b100000) << 1);

    // Формирование маски для порта GPIOB
    let port_b = ((on & 0b000011) << 3) | ((on & 0b010000) << 2);

    // Формирование масок всех выводов светодиодов
    let led_pins_a = (1 << 8) | (1 << 9) | (1 << 6);
    let led_pins_b = (1 << 3) | (1 << 4) | (1 << 6);

    // Запись в регистр BSRR порта GPIOA
    dp.GPIOA
        .bsrr()
        .write(|w| unsafe { w.bits(port_a | ((led_pins_a & !port_a) << 16)) });

    // Запись в регистр BSRR порта GPIOB
    dp.GPIOB
        .bsrr()
        .write(|w| unsafe { w.bits(port_b | ((led_pins_b & !port_b) << 16)) });
}

// Подсчёт прошедшего времени
#[exception]
fn SysTick() {
    TICKS_MS.fetch_add(1, Relaxed);
}

// Обновление состояния кнопки A0
#[interrupt]
fn EXTI0() {
    let (exti, gpio) = unsafe { (&*pac::EXTI::ptr(), &*pac::GPIOA::ptr()) };
    exti.pr().write(|w| w.pr0().clear());
    A0_PRESSED.store(gpio.idr().read().idr0().bit_is_clear(), Relaxed);
}

// Обновление состояния кнопки A4
#[interrupt]
fn EXTI1() {
    let (exti, gpio) = unsafe { (&*pac::EXTI::ptr(), &*pac::GPIOC::ptr()) };
    exti.pr().write(|w| w.pr1().clear());
    A4_PRESSED.store(gpio.idr().read().idr1().bit_is_clear(), Relaxed);
}

#[entry]
fn main() -> ! {
    rtt_init_print!();

    // Получение лоступа к переферии и таймеру
    let dp = pac::Peripherals::take().unwrap();
    let mut systick = cortex_m::Peripherals::take().unwrap().SYST;

    // Настройка тактирования
    configure_clock(&dp);

    // Нстройка конфигурации GPIO
    configure_pins(&dp);
    
    // Настройка EXTI0, EXTI1 и NVIC
    configure_button_interrupts(&dp);

    // Настройка системного таймера SysTick
    systick.set_clock_source(SystClkSource::Core); // Выбор источника тактирования
    systick.set_reload(CORE_HZ / 1_000 - 1); // Установка периода таймера
    systick.clear_current(); // Сброс значения счетчика
    systick.enable_interrupt(); // Разрешаем прерывания
    systick.enable_counter(); // Запуск счетчика

    let mut button1 = Button::new();
    let mut button2 = Button::new();
    let mut garland = Garland::new();
    let mut last_tick = 0; // Последняя обработанная миллисекунда
    let mut last_leds = 0; // Предыдущая записанная в GPIO битовая маска светодиодов
    rprintln!("L2 variant 6: buttons A4/A0, LEDs D3 D5 D7 D8 D10 D12");

    loop {
        let now = TICKS_MS.load(Relaxed);
        if now == last_tick {
            continue;
        }
        last_tick = now;

        if let Some(press) = button2.update(A0_PRESSED.load(Relaxed), now) {
            garland.apply_button2(press, now);
        }
        if let Some(press) = button1.update(A4_PRESSED.load(Relaxed), now) {
            garland.apply_button1(press, now);
        }

        let leds = garland.update_leds(now);
        // MCUViewer читает эти простые значения напрямую из RAM через ST-LINK.
        // Нумерацию выбранного диода и набора показываем с единицы, как для человека.
        unsafe {
            write_volatile(&raw mut PLOT_LED_MASK, u32::from(leds));
            write_volatile(&raw mut PLOT_ACTIVE_COUNT, garland.active_count as u32);
            write_volatile(&raw mut PLOT_SELECTED_LED, garland.selected_led as u32 + 1);
            write_volatile(&raw mut PLOT_FREQUENCY_SET, garland.frequency_set as u32 + 1);
            write_volatile(
                &raw mut PLOT_SELECTED_FREQUENCY_X10,
                garland.leds[garland.selected_led].frequency,
            );
        }
        if leds != last_leds {
            write_leds(&dp, leds);
            last_leds = leds;
            rprintln!("t_ms={} leds={:06b}", now, leds);
        }
    }
}

// /home/magos/Work/Programing/Rust_Propraming/Laboratory_Practice/target/thumbv7em-none-eabihf/release/l2_pac
