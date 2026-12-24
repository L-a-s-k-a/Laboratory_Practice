#include "stm32f4xx.h"
#include "stm32f429xx.h"

#define RCC_AHB1ENR         (*(uint32_t*)(0x40023800UL + 0x30UL))
#define GPIOD_MODER         (*(uint32_t*)(0x40020C00UL + 0x00UL))
#define GPIOD_PUPDR         (*(uint32_t*)(0x40020C00UL + 0x0CUL))
#define GPIOD_IDR           (*(uint32_t*)(0x40020C00UL + 0x10UL))
#define GPIOD_BSRR          (*(uint32_t*)(0x40020C00UL + 0x18UL))

#define RCC_GPIOD_EN        (1UL << 3)

#define MODE_PD2_MASK       (3UL << 4)
#define MODE_PD3_MASK       (3UL << 6)
#define MODE_PD4_OUT        (1UL << 8)
#define MODE_PD5_OUT        (1UL << 10)
#define MODE_PD6_OUT        (1UL << 12)
#define MODE_PD7_OUT        (1UL << 14)
#define MODE_PD7_MASK       (3UL << 14)

#define PUPD_PD2_PU         (1UL << 4)
#define PUPD_PD3_PU         (1UL << 6)
#define PUPD_PD4_MASK       (3UL << 8)
#define PUPD_PD5_MASK       (3UL << 10)
#define PUPD_PD6_MASK       (3UL << 12)
#define PUPD_PD7_PU         (1UL << 14)
#define PUPD_PD7_MASK       (3UL << 14)

#define IDR_PD2             (1UL << 2)
#define IDR_PD3             (1UL << 3)
#define IDR_PD7             (1UL << 7)

#define BSRR_BS4            (1UL << 4)
#define BSRR_BS5            (1UL << 5)
#define BSRR_BS6            (1UL << 6)
#define BSRR_BS7            (1UL << 7)

#define BSRR_BR4            (1UL << 20)
#define BSRR_BR5            (1UL << 21)
#define BSRR_BR6            (1UL << 22)
#define BSRR_BR7            (1UL << 23)


#define SET_BIT(REG, BIT)   ((REG) |= (BIT))
#define CLEAR_BIT(REG, BIT) ((REG) &= ~(BIT))
#define READ_BIT(REG, BIT)  ((REG) & (BIT))
#define WRITE_REG(REG, VAL) ((REG) = (VAL))

void GPIO_Ini(void);
void Delay(uint32_t count);
uint8_t Read_PD7(void);
void LEDs(uint8_t step);

void GPIO_Ini_Mac(void);
void Delay_Mac(uint32_t count);
uint8_t Read_PD7_Mac(void);
void LEDs_Mac(uint8_t step);

void GPIO_Ini_Dir(void);
void Delay_Dir(uint32_t count);
uint8_t Read_PD7_Dir(void);
void LEDs_Dir(uint8_t step);

void led_set(uint8_t count, uint8_t blink_on);

void Var_Dir(void);
void Var_Mac(void);
void Var_CMSIS(void);
void Dop(void);
