#include "init.h"

void GPIO_Ini(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIODEN);
    SET_BIT(GPIOD->MODER, GPIO_MODER_MODE4_0 | GPIO_MODER_MODE5_0 | GPIO_MODER_MODE6_0);
    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODE3 | GPIO_MODER_MODE7);
    SET_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR3_0);
    CLEAR_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR4 | GPIO_PUPDR_PUPDR5 | GPIO_PUPDR_PUPDR6 | GPIO_PUPDR_PUPDR7);
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BR4 | GPIO_BSRR_BR5 | GPIO_BSRR_BR6 | GPIO_BSRR_BR7);
}
void GPIO_Ini_Mac(void)
{
    SET_BIT(RCC_AHB1ENR, RCC_GPIOD_EN);
    SET_BIT(GPIOD_MODER, MODE_PD4_OUT | MODE_PD5_OUT | MODE_PD6_OUT);
    CLEAR_BIT(GPIOD_MODER, MODE_PD3_MASK | MODE_PD7_MASK);
    SET_BIT(GPIOD_PUPDR, PUPD_PD3_PU);
    CLEAR_BIT(GPIOD_PUPDR, PUPD_PD4_MASK | PUPD_PD5_MASK | PUPD_PD6_MASK | PUPD_PD7_MASK);
    WRITE_REG(GPIOD_BSRR, BSRR_BR4 | BSRR_BR5 | BSRR_BR6 | BSRR_BR7);
}
void GPIO_Ini_Dir(void)
{
    *(uint32_t*)(0x40023800UL + 0x30UL) |= 0x08UL;
    *(uint32_t*)(0x40020C00UL + 0x00UL) |= 0x1500UL;
    *(uint32_t*)(0x40020C00UL + 0x00UL) &= ~0xC0C0UL;
    *(uint32_t*)(0x40020C00UL + 0x0CUL) |= 0x0040UL;
    *(uint32_t*)(0x40020C00UL + 0x0CUL) &= ~0xFF00UL;
    *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x00F00000UL;
}

void Delay(uint32_t count)
{
    while (count--)
    {
        (void)GPIOD->IDR;
    }
}
void Delay_Mac(uint32_t count)
{
    while (count--)
    {
        (void)GPIOD_IDR;
    }
}
void Delay_Dir(uint32_t count)
{
    while (count--)
    {
        (void)(*(uint32_t*)(0x40020C00UL + 0x10UL));
    }
}

uint8_t Read_PD7(void)
{
    uint8_t state;
    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODE7);
    SET_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR7_0);
    Delay(20);
    state = (READ_BIT(GPIOD->IDR, GPIO_IDR_IDR_7) != 0) ? 1 : 0;
    CLEAR_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR7);
    return state;
}
uint8_t Read_PD7_Mac(void)
{
    uint8_t state;
    CLEAR_BIT(GPIOD_MODER, MODE_PD7_MASK);
    SET_BIT(GPIOD_PUPDR, PUPD_PD7_PU);
    Delay_Mac(2);
    state = (READ_BIT(GPIOD_IDR, IDR_PD7) != 0) ? 1 : 0;
    CLEAR_BIT(GPIOD_PUPDR, PUPD_PD7_MASK);
    return state;
}
uint8_t Read_PD7_Dir(void)
{
    uint8_t state;
    *(uint32_t*)(0x40020C00UL + 0x00UL) &= ~0xC000UL;
    *(uint32_t*)(0x40020C00UL + 0x0CUL) |= 0x4000UL; 
    (void)(*(uint32_t*)(0x40020C00UL + 0x10UL));     
    state = ((*(uint32_t*)(0x40020C00UL + 0x10UL) & 0x80UL) != 0) ? 1 : 0;
    *(uint32_t*)(0x40020C00UL + 0x0CUL) &= ~0xC000UL; /* PD7 -> No pull (00) */
    return state;
}

void LEDs(uint8_t step)
{
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BR4 | GPIO_BSRR_BR5 | GPIO_BSRR_BR6);
    if (step >= 1) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS4);
    if (step >= 2) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS5);
    if (step >= 3) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS6);
}
void LEDs_Mac(uint8_t step)
{
    WRITE_REG(GPIOD_BSRR, BSRR_BR4 | BSRR_BR5 | BSRR_BR6);
    if (step >= 1) WRITE_REG(GPIOD_BSRR, BSRR_BS4);
    if (step >= 2) WRITE_REG(GPIOD_BSRR, BSRR_BS5);
    if (step >= 3) WRITE_REG(GPIOD_BSRR, BSRR_BS6);
}
void LEDs_Dir(uint8_t step)
{
    *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x00700000UL; 
    if (step >= 1) *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x10UL;
    if (step >= 2) *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x20UL;
    if (step >= 3) *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x40UL;
}




void Var_CMSIS(void)
{
    uint8_t led_step = 0;      
    uint8_t but3_prev = 1;     
    uint8_t but7_prev = 1;     
    uint8_t pd7_out = 0;    
    GPIO_Ini();

    while (1)
    {
        uint8_t but7_curr = Read_PD7();

        if (but7_curr == 0 && but7_prev == 1)
        {
            Delay(50000);
            if (Read_PD7() == 0)
            {
                pd7_out = !pd7_out;
                while (Read_PD7() == 0)
                {
                    Delay(10000);
                }
                Delay(50000);
                but7_curr = 1;
            }
        }
        but7_prev = but7_curr;
        if (pd7_out == 1)
        {
            SET_BIT(GPIOD->MODER, GPIO_MODER_MODE7_0);
            SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS7);
            SET_BIT(GPIOD->MODER, GPIO_MODER_MODE3);
            but3_prev = 1;
            LEDs(0);
        }
        else
        {
            CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODE7);
            SET_BIT(GPIOD->BSRR, GPIO_BSRR_BR7);
            CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODE3);
            LEDs(led_step);
        }
        if (pd7_out == 0)
        {
            uint8_t but3_curr = (READ_BIT(GPIOD->IDR, GPIO_IDR_IDR_3) != 0) ? 1 : 0;
            if (but3_curr == 0 && but3_prev == 1)
            {
                Delay(50000);
                if (READ_BIT(GPIOD->IDR, GPIO_IDR_IDR_3) == 0)
                {
                    led_step++;
                    if (led_step > 3)
                    {
                        led_step = 0;
                    }
                    LEDs_(led_step);
                }
            }
            but3_prev = but3_curr;
        }
        Delay(10000);
    }
}

void Var_Mac(void)
{
    uint8_t led_step = 0;      
    uint8_t but3_prev = 1;     
    uint8_t but7_prev = 1;     
    uint8_t pd7_out = 0;    
    GPIO_Ini_Mac();

    while (1)
    {
        uint8_t but7_curr = Read_PD7_Mac();

        if (but7_curr == 0 && but7_prev == 1)
        {
            Delay_Mac(50000);
            if (Read_PD7_Mac() == 0)
            {
                pd7_out = !pd7_out;
                while (Read_PD7_Mac() == 0)
                {
                    Delay_Mac(10000);
                }
                Delay_Mac(50000);
                but7_curr = 1;
            }
        }
        but7_prev = but7_curr;

        if (pd7_out == 1)
        {
            SET_BIT(GPIOD_MODER, MODE_PD7_OUT);
            WRITE_REG(GPIOD_BSRR, BSRR_BS7);
            SET_BIT(GPIOD_MODER, MODE_PD3_MASK);
            but3_prev = 1;
            LEDs_Mac(0);
        }
        else
        {
            CLEAR_BIT(GPIOD_MODER, MODE_PD7_MASK);
            WRITE_REG(GPIOD_BSRR, BSRR_BR7);
            CLEAR_BIT(GPIOD_MODER, MODE_PD3_MASK);
            LEDs_PD4_PD6_Mac(led_step);
        }

        if (pd7_out == 0)
        {
            uint8_t but3_curr = (READ_BIT(GPIOD_IDR, IDR_PD3) != 0) ? 1 : 0;
            if (but3_curr == 0 && but3_prev == 1)
            {
                Delay_Mac(50000);
                if (READ_BIT(GPIOD_IDR, IDR_PD3) == 0)
                {
                    led_step++;
                    if (led_step > 3)
                    {
                        led_step = 0;
                    }
                    LEDs_Mac(led_step);
                }
            }
            but3_prev = but3_curr;
        }
        Delay_Mac(10000);
    }
}

void Var_Dir(void)
{
    uint8_t led_step = 0;      
    uint8_t but3_prev = 1;     
    uint8_t but7_prev = 1;     
    uint8_t pd7_out = 0;    
    GPIO_Ini_Dir();

    while (1)
    {
        uint8_t but7_curr = Read_PD7_Dir();

        if (but7_curr == 0 && but7_prev == 1)
        {
            Delay(50000);
            if (Read_PD7_Dir() == 0)
            {
                pd7_out = !pd7_out;
                while (Read_PD7_Dir() == 0)
                {
                    Delay_Dir(10000);
                }
                Delay_Dir(50000);
                but7_curr = 1;
            }
        }
        but7_prev = but7_curr;

        if (pd7_out == 1)
        {
            *(uint32_t*)(0x40020C00UL + 0x00UL) |= 0x4000UL;  /* PD7 -> Output (01) */
            *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x80UL;     /* PD7 -> Вкл */
            *(uint32_t*)(0x40020C00UL + 0x00UL) |= 0x00C0UL;  /* PD3 -> Analog (11) */
            but3_prev = 1;
            LEDs_Dir(0);
        }
        else
        {
            *(uint32_t*)(0x40020C00UL + 0x00UL) &= ~0xC000UL;   /* PD7 -> Input (00) */
            *(uint32_t*)(0x40020C00UL + 0x18UL) = 0x00800000UL; /* PD7 -> Выкл */
            *(uint32_t*)(0x40020C00UL + 0x00UL) &= ~0x00C0UL;   /* PD3 -> Input (00) */
            LEDs_Dir(led_step);
        }

        if (pd7_out == 0)
        {
            uint8_t but3_curr = ((*(uint32_t*)(0x40020C00UL + 0x10UL) & 0x08UL) != 0) ? 1 : 0;
            if (but3_curr == 0 && but3_prev == 1)
            {
                Delay(50000);
                if ((*(uint32_t*)(0x40020C00UL + 0x10UL) & 0x08UL) == 0)
                {
                    led_step++;
                    if (led_step > 3)
                    {
                        led_step = 0;
                    }
                    LEDs_Dir(led_step);
                }
            }
            but3_prev = but3_curr;
        }
        Delay_Dir(20000);
    }
}

void led_set(uint8_t count, uint8_t blink_on)
{
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BR4 | GPIO_BSRR_BR5 | GPIO_BSRR_BR6 | GPIO_BSRR_BR7);
    if (blink_on == 1)
    {
        if (count >= 1) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS4);
        if (count >= 2) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS5);
        if (count >= 3) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS6);
        if (count >= 4) SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS7);
    }
}

void Dop(void)
{
    uint8_t led_count = 0;             
    uint32_t hold_1 = 0;                /* Счётчик проходов цикла при удержании 1-й кнопки (PD3) */
    uint8_t flag_1 = 0;               
    uint32_t hold_2 = 0;                /* Счётчик проходов цикла при удержании 2-й кнопки (PD2) */
    uint8_t flag_2 = 0;                 
    uint32_t blink_period = 300000;     
    uint32_t blink_counter = 0;         /* Счётчик проходов цикла для мерцания */
    uint8_t blink_flag = 1;             

    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIODEN);
    SET_BIT(GPIOD->MODER, GPIO_MODER_MODE4_0 | GPIO_MODER_MODE5_0 | GPIO_MODER_MODE6_0 | GPIO_MODER_MODE7_0);
    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
    SET_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR2_0 | GPIO_PUPDR_PUPDR3_0);
    CLEAR_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR4 | GPIO_PUPDR_PUPDR5 | GPIO_PUPDR_PUPDR6 | GPIO_PUPDR_PUPDR7);
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BR4 | GPIO_BSRR_BR5 | GPIO_BSRR_BR6 | GPIO_BSRR_BR7);

    while (1)
    {
        uint8_t but_1 = (READ_BIT(GPIOD->IDR, GPIO_IDR_IDR_3) == 0) ? 1 : 0;
        if (but_1)
        {
            hold_1++;
            if (hold_1 >= 150000 && flag_1 == 0)
            {
                if (led_count > 0)
                {
                    led_count--;
                }
                flag_1 = 1;
            }
        }
        else
        {
            if (hold_1 >= 15000 && flag_1 == 0)
            {
                if (led_count < 4)
                {
                    led_count++;
                }
            }
            hold_1 = 0;
            flag_1 = 0;
        }


        uint8_t but_2 = (READ_BIT(GPIOD->IDR, GPIO_IDR_IDR_2) == 0) ? 1 : 0;
        if (but_2)
        {
            hold_2++;
            if (hold_2 >= 150000 && flag_2 == 0)
            {
                if (blink_period < 300000)
                {
                    blink_period += 100000;
                }
                flag_2 = 1;
            }
        }
        else
        {
            if (hold_2 >= 15000 && flag_2 == 0)
            {
                if (blink_period > 100000)
                {
                    blink_period -= 100000;
                }
            }
            hold_2 = 0;
            flag_2 = 0;
        }

        if (led_count == 0)
        {
            blink_counter = 0;
            blink_flag = 1;
            led_set(0, 0);
        }
        else
        {
            blink_counter++;
            if (blink_counter >= blink_period)
            {
                blink_counter = 0;
                blink_flag = !blink_flag;
            }
            led_set(led_count, blink_flag);
        }
    }
}
