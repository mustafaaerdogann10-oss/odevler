// Bilgisayardan (C#) UART ile gelen mesaj ve saati 16x2 LCD'ye yazar
// Kart : Tiva C LaunchPad (TM4C123GH6PM), 16 MHz
// LCD  : PB0=RS, PB1=E, PB4..PB7=D4..D7, RW=GND
// UART : UART0 (PA0=RX, PA1=TX, USB kablosu uzerinden), 9600 8N1
//
// Gelen satirlar:
//   M<mesaj>\n      -> LCD 1. satir     ornek: MMerhaba
//   T<ss:dd:sn>\n   -> LCD 2. satir     ornek: T17:54:30

#include <stdint.h>
#include "inc/tm4c123gh6pm.h"

#define RS 0x01
#define EN 0x02
#define SATIR_MAX 20

// ---------- Gecikme (SysTick, 16 MHz) ----------
void delay_us(uint32_t us)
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

// ---------- LCD (4 bit) ----------
void lcd_nibble(uint8_t n, uint8_t rs)      // n'in ust 4 biti gonderilir
{
    uint32_t veri = (n & 0xF0) | (rs ? RS : 0);

    GPIO_PORTB_DATA_R = (GPIO_PORTB_DATA_R & ~0xF3u) | veri;
    delay_us(1);
    GPIO_PORTB_DATA_R |= EN;
    delay_us(1);
    GPIO_PORTB_DATA_R &= ~EN;
    delay_us(1);
}

void lcd_byte(uint8_t b, uint8_t rs)
{
    lcd_nibble(b, rs);
    lcd_nibble((uint8_t)(b << 4), rs);
    delay_us(50);
}

void lcd_komut(uint8_t k)
{
    lcd_byte(k, 0);
    if (k <= 0x03) delay_ms(2);             // temizle / basa don yavastir
}

// Satiri yazar, kalan yerleri boslukla doldurur (satir: 0 veya 1)
void lcd_satir(uint8_t satir, const char *s)
{
    uint8_t i;

    lcd_komut(satir ? 0xC0 : 0x80);
    for (i = 0; i < 16; i++)
        lcd_byte(*s ? (uint8_t)*s++ : ' ', 1);
}

void lcd_init(void)
{
    SYSCTL_RCGCGPIO_R |= 0x02;              // Port B
    while ((SYSCTL_PRGPIO_R & 0x02) == 0);

    GPIO_PORTB_AFSEL_R &= ~0xF3u;
    GPIO_PORTB_AMSEL_R &= ~0xF3u;
    GPIO_PORTB_DIR_R |= 0xF3;
    GPIO_PORTB_DEN_R |= 0xF3;
    GPIO_PORTB_DATA_R &= ~0xF3u;

    delay_ms(50);
    lcd_nibble(0x30, 0); delay_ms(5);
    lcd_nibble(0x30, 0); delay_ms(1);
    lcd_nibble(0x30, 0); delay_ms(1);
    lcd_nibble(0x20, 0); delay_ms(1);       // 4 bit mod

    lcd_komut(0x28);                        // 4 bit, 2 satir, 5x8
    lcd_komut(0x0C);                        // ekran acik, imlec kapali
    lcd_komut(0x06);                        // imlec saga kayar
    lcd_komut(0x01);                        // ekrani temizle
}

// ---------- UART0 ----------
void uart_init(void)
{
    SYSCTL_RCGCUART_R |= 0x01;
    SYSCTL_RCGCGPIO_R |= 0x01;              // Port A
    while ((SYSCTL_PRUART_R & 0x01) == 0);
    while ((SYSCTL_PRGPIO_R & 0x01) == 0);

    GPIO_PORTA_AFSEL_R |= 0x03;
    GPIO_PORTA_PCTL_R = (GPIO_PORTA_PCTL_R & ~0xFFu) | 0x11;
    GPIO_PORTA_AMSEL_R &= ~0x03u;
    GPIO_PORTA_DEN_R |= 0x03;

    UART0_CTL_R = 0;
    UART0_IBRD_R = 104;                     // 16 MHz / (16 * 9600) = 104,1667
    UART0_FBRD_R = 11;                      // 0,1667 * 64 + 0,5 = 11
    UART0_LCRH_R = 0x70;                    // 8 bit, paritesiz, 1 stop, FIFO acik
    UART0_CC_R = 0;                         // sistem saati
    UART0_CTL_R = 0x301;                    // UART, TX, RX acik
}

char uart_oku(void)
{
    while (UART0_FR_R & 0x10);              // RX FIFO bos iken bekle
    return (char)(UART0_DR_R & 0xFF);
}

// '\n' gelene kadar okur. Fazla karakterler atilir.
void uart_satir_oku(char *buf)
{
    uint8_t i = 0;
    char c;

    while ((c = uart_oku()) != '\n')
    {
        if (c != '\r' && i < SATIR_MAX - 1)
            buf[i++] = c;
    }
    buf[i] = '\0';
}

// ---------- Ana program ----------
int main(void)
{
    char gelen[SATIR_MAX];
    char saat[] = "Saat: --:--:--";
    uint8_t i;

    lcd_init();
    uart_init();

    lcd_satir(0, "Veri bekleniyor");
    lcd_satir(1, saat);

    while (1)
    {
        uart_satir_oku(gelen);

        if (gelen[0] == 'M')                // mesaj
        {
            lcd_satir(0, &gelen[1]);
        }
        else if (gelen[0] == 'T')           // saat
        {
            for (i = 0; i < 8 && gelen[1 + i] != '\0'; i++)
                saat[6 + i] = gelen[1 + i];
            lcd_satir(1, saat);
        }
    }
}
