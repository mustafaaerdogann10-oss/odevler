/*
 * Odev 1: Tiva C (TM4C123G) ile 16x2 LCD (HD44780) surme - 4-bit mod
 *
 * Baglanti:
 *   LCD RS  -> PB0      LCD E   -> PB1      LCD RW -> GND
 *   LCD D4..D7 -> PB4..PB7
 *   VSS -> GND, VDD -> +5V (VBUS), V0 -> 10k pot orta ucu, A -> +5V (direncle), K -> GND
 */
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

// ---- Pin tanimlari ----
#define LCD_PORT GPIO_PORTB_BASE
#define LCD_RS   GPIO_PIN_0
#define LCD_E    GPIO_PIN_1
#define LCD_DATA (GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7)

// ---- LCD komutlari (datasheet komut tablosu) ----
#define LCD_TEMIZLE      0x01  // ekrani sil
#define LCD_EVE_DON      0x02  // imleci basa al, kaydirmayi sifirla
#define LCD_GIRIS_MODU   0x06  // her yazimdan sonra imlec saga kayar
#define LCD_EKRAN_AC     0x0C  // ekran acik, imlec kapali
#define LCD_IMLEC_AC     0x0F  // ekran acik, imlec acik + yanip soner
#define LCD_FONKSIYON    0x28  // 4-bit, 2 satir, 5x8 nokta
#define LCD_KAYDIR_SOL   0x18  // ekrani sola kaydir
#define LCD_KAYDIR_SAG   0x1C  // ekrani saga kaydir

// Milisaniye bekleme (SysCtlDelay dongusu 3 saat cevrimi surer)
void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

// Mikrosaniye bekleme
void bekle_us(uint32_t us)
{
    SysCtlDelay((SysCtlClockGet() / 3000000) * us);
}

// Verinin ust 4 bitini PB4-PB7'ye yazar, sonra E pinine 1-0 darbesi verir
void LCD_Yarim(uint8_t veri)
{
    GPIOPinWrite(LCD_PORT, LCD_DATA, veri & 0xF0); // maskeleme: sadece ust 4 bit (PB4-PB7'ye denk gelir)
    GPIOPinWrite(LCD_PORT, LCD_E, LCD_E);          // E = 1
    bekle_us(2);
    GPIOPinWrite(LCD_PORT, LCD_E, 0);              // E = 0 (LCD veriyi bu inis kenarinda okur)
    bekle_us(2);
}

// Komut baytini gonderir: RS = 0, once ust sonra alt 4 bit
void LCD_Komut(uint8_t komut)
{
    GPIOPinWrite(LCD_PORT, LCD_RS, 0);   // RS = 0 -> komut
    LCD_Yarim(komut);                    // ust 4 bit
    LCD_Yarim(komut << 4);               // alt 4 bit (4 bit sola kaydirip ust yariya getiriyoruz)
    bekle_us(50);                        // RW toprakta, busy flag okunmaz -> yeterli sure bekle
}

// Karakter (ASCII) gonderir: RS = 1, once ust sonra alt 4 bit
void LCD_Karakter(char c)
{
    GPIOPinWrite(LCD_PORT, LCD_RS, LCD_RS); // RS = 1 -> veri
    LCD_Yarim(c);
    LCD_Yarim(c << 4);
    bekle_us(50);
}

// Ekrani siler (bu komut yavas: en az 2 ms)
void LCD_Temizle(void)
{
    LCD_Komut(LCD_TEMIZLE);
    bekle_ms(2);
}

// Imleci eve getirir ve ekran kaymasini sifirlar (bu da yavas komut)
void LCD_EveDon(void)
{
    LCD_Komut(LCD_EVE_DON);
    bekle_ms(2);
}

// LCD baslatma sirasi
void LCD_Baslat(void)
{
    GPIOPinWrite(LCD_PORT, LCD_RS | LCD_E | LCD_DATA, 0);
    bekle_ms(20);              // enerji verildikten sonra en az 15 ms

    GPIOPinWrite(LCD_PORT, LCD_RS, 0);
    LCD_Yarim(0x30);           // 1. kez 0x30 (sadece ust 4 bit)
    bekle_ms(5);
    LCD_Yarim(0x30);           // 2. kez
    bekle_ms(5);
    LCD_Yarim(0x30);           // 3. kez -> LCD ile senkronizasyon
    bekle_ms(5);
    LCD_Yarim(0x20);           // 4-bit moda gec
    bekle_ms(5);

    LCD_Komut(LCD_FONKSIYON);   // 0x28: 4-bit, 2 satir, 5x8
    LCD_Komut(LCD_EKRAN_AC);    // 0x0C: ekran acik, imlec kapali
    LCD_Komut(LCD_GIRIS_MODU);  // 0x06: imlec saga kayar
    LCD_Temizle();              // 0x01: ekrani temizle
}

// Imleci konuma tasir: 1. satir 0x80 + sutun, 2. satir 0xC0 + sutun
// satir: 1 veya 2, sutun: 0..15
void LCD_Git(uint8_t satir, uint8_t sutun)
{
    if (satir == 1)
        LCD_Komut(0x80 + sutun);
    else
        LCD_Komut(0xC0 + sutun);
}

// Metni karakter karakter yazar
void LCD_Yazi(const char *s)
{
    while (*s)
    {
        LCD_Karakter(*s);
        s++;
    }
}

// Metni verilen satirda ortalayarak yazar (16 sutun varsayilir)
void LCD_Ortala(uint8_t satir, const char *s)
{
    uint8_t uzunluk = strlen(s);
    uint8_t sutun = (16 - uzunluk) / 2;
    LCD_Git(satir, sutun);
    LCD_Yazi(s);
}

int main(void)
{
    uint8_t i;

    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN); // 40 MHz

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB)) {}

    GPIOPinTypeGPIOOutput(LCD_PORT, LCD_RS | LCD_E | LCD_DATA);

    LCD_Baslat();

    // 1) Ad soyad (1. satir) ve ogrenci numarasi (2. satir) ortalanmis (Turkce harf yok!)
    LCD_Ortala(1, "Mustafa erdo");        // <-- kendi adini yaz
    LCD_Ortala(2, "g210100046");      // <-- kendi ogrenci numaraný yaz

    // 2) Toplam 3 saniye bekle; icinde imleci ac/kapat komutunu goster
    bekle_ms(1000);
    LCD_Komut(LCD_IMLEC_AC);          // imleci ac (yanip soner)
    bekle_ms(1000);
    LCD_Komut(LCD_EKRAN_AC);          // imleci kapat
    bekle_ms(1000);

    // 3) Ekrani temizle, 2. satirda yazi sagdan sola kaysin
    LCD_Temizle();

    while (1)
    {
        // Yaziyi 2. satirin gorunmeyen kismina (sutun 16, adres 0x50) yaz
        LCD_Git(2, 16);
        LCD_Yazi("MIKROISLEMCI");

        // Ekrani bir saga, bir sola kaydirma komutunu da kullan (gorunmez, sadece gosterim)
        LCD_Komut(LCD_KAYDIR_SAG);
        LCD_Komut(LCD_KAYDIR_SOL);

        // Ekrani sola kaydir: yazi sagdan girip soldan cikar (16 + 12 = 28 adim)
        for (i = 0; i < 28; i++)
        {
            LCD_Komut(LCD_KAYDIR_SOL);
            bekle_ms(300);
        }

        LCD_Temizle();                // yaziyi sil
        LCD_EveDon();                 // kaymayi sifirla, bastan baslasin
    }
}
