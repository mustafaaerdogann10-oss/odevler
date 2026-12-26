#include <stdint.h>
#include "inc/tm4c123gh6pm.h"

// PB0=RS, PB1=E, PB4..PB7 = D4..D7
#define RS 0x01
#define EN 0x02

void delay_us(uint32_t us)          // SysTick ile (16 MHz)
{
    NVIC_ST_RELOAD_R = 16 * us - 1;
    NVIC_ST_CURRENT_R = 0;
    NVIC_ST_CTRL_R = 0x05;
    while ((NVIC_ST_CTRL_R & 0x10000) == 0);
    NVIC_ST_CTRL_R = 0;
}

void delay_ms(uint32_t ms)
{
    while (ms--) delay_us(1000);
}

void lcd_nibble(uint8_t n, uint8_t rs)
{
    uint32_t v = ((n & 0x0F) << 4) | (rs ? RS : 0);
    GPIO_PORTB_DATA_R = v;
    delay_us(1);
    GPIO_PORTB_DATA_R = v | EN;     // E yükselen kenar
    delay_us(1);
    GPIO_PORTB_DATA_R = v;          // E düþen kenar -> veri okunur
    delay_us(50);
}

void lcd_cmd(uint8_t c)
{
    lcd_nibble(c >> 4, 0);
    lcd_nibble(c, 0);
    if (c < 4) delay_ms(2);         // clear / home uzun sürer
}

void lcd_char(char c)
{
    lcd_nibble(c >> 4, 1);
    lcd_nibble(c, 1);
}

void lcd_print(const char *s)
{
    while (*s) lcd_char(*s++);
}

void lcd_init(void)
{
    delay_ms(50);
    lcd_nibble(0x3, 0); delay_ms(5);
    lcd_nibble(0x3, 0); delay_us(150);
    lcd_nibble(0x3, 0); delay_us(150);
    lcd_nibble(0x2, 0);             // 4-bit moda geç
    lcd_cmd(0x28);                  // 4-bit, 2 satýr, 5x8
    lcd_cmd(0x0C);                  // ekran açýk, imleç kapalý
    lcd_cmd(0x06);                  // imleç saða ilerlesin
    lcd_cmd(0x01);                  // ekraný temizle
}

void gpio_init(void)
{
    SYSCTL_RCGCGPIO_R |= 0x02;                  // Port B clock
    while ((SYSCTL_PRGPIO_R & 0x02) == 0);
    GPIO_PORTB_AFSEL_R &= ~0xF3;
    GPIO_PORTB_AMSEL_R &= ~0xF3;
    GPIO_PORTB_DIR_R   |=  0xF3;                // PB0,1,4-7 çýkýþ
    GPIO_PORTB_DEN_R   |=  0xF3;
}

void timer0_init(void)                          // 1 saniyelik periyodik sayaç
{
    SYSCTL_RCGCTIMER_R |= 0x01;
    while ((SYSCTL_PRTIMER_R & 0x01) == 0);
    TIMER0_CTL_R  = 0;
    TIMER0_CFG_R  = 0x00;                       // 32-bit
    TIMER0_TAMR_R = 0x02;                       // periyodik
    TIMER0_TAILR_R = 16000000 - 1;              // 16 MHz -> 1 sn
    TIMER0_ICR_R  = 0x01;
    TIMER0_CTL_R |= 0x01;
}

void show_time(uint8_t h, uint8_t m, uint8_t s)
{
    char buf[9];
    buf[0] = '0' + h / 10;  buf[1] = '0' + h % 10;  buf[2] = ':';
    buf[3] = '0' + m / 10;  buf[4] = '0' + m % 10;  buf[5] = ':';
    buf[6] = '0' + s / 10;  buf[7] = '0' + s % 10;  buf[8] = 0;
    lcd_cmd(0xC4);                              // 2. satýr, 5. sütun
    lcd_print(buf);
}

int main(void)


{
    uint8_t h = 0, m = 0, s = 0;                // baþlangýç saati

    gpio_init();
    timer0_init();
    lcd_init();

    lcd_cmd(0x84);                              // 1. satýr, 5. sütun
    lcd_print("SAAT");
    show_time(h, m, s);

    while (1)
    {
        if (TIMER0_RIS_R & 0x01)                // 1 saniye doldu mu?
        {
            TIMER0_ICR_R = 0x01;
            if (++s == 60) { s = 0;
                if (++m == 60) { m = 0;
                    if (++h == 24) h = 0; } }
            show_time(h, m, s);
        }
    }
}
