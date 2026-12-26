#include <stdint.h>
#include <stdbool.h>

#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/adc.h"
#include "driverlib/uart.h"
#include "inc/hw_ints.h"
#include "driverlib/interrupt.h"
#include "driverlib/timer.h"
#include "inc/hw_types.h"

#define LCD_rs  GPIO_PIN_2
#define LCD_E   GPIO_PIN_3
#define LCD_data (GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7)

volatile uint8_t saat=0,dakika=0,saniye=0;

void timer0_kesme();
void timer0_baslat();
void bekle_ms(uint32_t ms);
void bekle_us(uint32_t us);
void komut_yaz(uint8_t komut);
void veri_yaz(uint8_t veri);
void konuma_git(uint8_t satir,uint8_t sutun);
void yazi_yaz(char *yazi,uint8_t satir);
void saat_goster();
void UART_Sayigonder(uint32_t sayi);
void ADC_Baslat(void);
uint32_t ADC_oku(void);
void UART_baslat(void);
void LCD_baslat();
void adc_goster(uint32_t adc_deger);

int main(void)
{

    uint32_t adc_deger=0;

    SysCtlClockSet(SYSCTL_SYSDIV_5 |
                   SYSCTL_USE_PLL |
                   SYSCTL_XTAL_16MHZ |
                   SYSCTL_OSC_MAIN);

    ADC_Baslat();
    UART_baslat();
    timer0_baslat();
    LCD_baslat();

    while(1){

        saat_goster();
        bekle_ms(100);
        adc_deger=ADC_oku();
        adc_goster(adc_deger);
        UART_Sayigonder(adc_deger);
        bekle_ms(50);

    }

}

void timer0_baslat(){

    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0));

    TimerConfigure(TIMER0_BASE,TIMER_CFG_PERIODIC);
    TimerLoadSet(TIMER0_BASE,TIMER_A,SysCtlClockGet()); // 1 saniyede taþacak
    TimerIntRegister(TIMER0_BASE,TIMER_A ,timer0_kesme); // kesme olunca dallanýlacak fonksiyon
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT); // timer0 kesme bayraðýný temizle
    TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT); // timer0 kesmeyi etkinleþtir
    TimerEnable(TIMER0_BASE,TIMER_A);  // timer ý etkinleþtir
    IntEnable(INT_TIMER0A);
    IntMasterEnable();  // genel kesmeleri aktif

}

void LCD_baslat(){

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB); // B portunu aktifleþtir

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB));  // B portunun aktifleþmesini bekle

    GPIOPinTypeGPIOOutput(GPIO_PORTB_BASE,LCD_data|LCD_E|LCD_rs );

    bekle_ms(15);

    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x30 | LCD_E);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x30);
    bekle_ms(5);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x30 | LCD_E);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x30);
    bekle_ms(5);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x30 | LCD_E);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x30);
    bekle_ms(5);

    // 4 bit moda geç
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x20 | LCD_E);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,0x20);
    bekle_us(100);


    //--------------------------------------------------------------

    komut_yaz(0x28);   // Function Set
    komut_yaz(0x0C);   // Display Control
    komut_yaz(0x06);   // Entry Mode Set
    komut_yaz(0x01);   // Clear Display
    bekle_ms(2);

}

void bekle_ms(uint32_t ms){

    SysCtlDelay((SysCtlClockGet()/3000)*ms);

}

void bekle_us(uint32_t us){

    SysCtlDelay((SysCtlClockGet()/3000000)*us);

}

void UART_Sayigonder(uint32_t sayi){

    UARTCharPut(UART0_BASE,(sayi>>24)&0xff); // üst 8 bit
    UARTCharPut(UART0_BASE,(sayi>>16)&0xff); // üst 8 bit
    UARTCharPut(UART0_BASE,(sayi>>8)&0xff); // üst 8 bit
    UARTCharPut(UART0_BASE,sayi & 0xff);  // alt 8 bit
    UARTCharPut(UART0_BASE, '\r');
}

void timer0_kesme(){

    TimerIntClear(TIMER0_BASE,TIMER_TIMA_TIMEOUT);
    saniye++;

    if(saniye>=60){
        saniye=0;
        dakika++;
        if(dakika>=60){
            dakika=0;
            saat++;
            if(saat>=24){
                saat=0;
            }
        }
    }
}

void saat_goster(){


    konuma_git(1,5);

    veri_yaz('0'+saat/10);
    veri_yaz('0'+saat%10);
    veri_yaz(':');
    veri_yaz('0'+dakika/10);
    veri_yaz('0'+dakika%10);
    veri_yaz(':');
    veri_yaz('0'+saniye/10);
    veri_yaz('0'+saniye%10);


}

void adc_goster(uint32_t adc_deger){

    uint8_t b1=0,b2=0,b3=0,b4=0,o1=0,o2=0,o3=0;
    double v=0;

    b1 = adc_deger % 10;
    b2 = (adc_deger / 10) % 10;
    b3 = (adc_deger / 100) % 10;
    b4 = (adc_deger / 1000) % 10;

    v= adc_deger*(3.3 / 4095.0);

    o3 = (uint8_t)v;
    o2 = (uint8_t)((v - o3) * 10);
    o1 = (uint8_t)((v - o3) * 100) % 10;

    konuma_git(2,1);

    veri_yaz('A');
    veri_yaz('D');
    veri_yaz('C');
    veri_yaz(':');
    veri_yaz('0'+b4);
    veri_yaz('0'+b3);
    veri_yaz('0'+b2);
    veri_yaz('0'+b1);
    veri_yaz(' ');
    veri_yaz(' ');
    veri_yaz('V');
    veri_yaz(':');
    veri_yaz('0'+o3);
    veri_yaz('.');
    veri_yaz('0'+o2);
    veri_yaz('0'+o1);


}

void ADC_Baslat(void){

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);

    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0));

    GPIOPinTypeADC(GPIO_PORTE_BASE,GPIO_PIN_3); // PÝN3 ü analog giriþ olarak ayarla

    ADCSequenceConfigure(ADC0_BASE,3,ADC_TRIGGER_PROCESSOR,0); // ADC0,SS3,iþlemci tetiklemeli,öncelik 0
    ADCSequenceStepConfigure(ADC0_BASE,
                             3,             // ss3
                             0,             // sequencer ýn 0. adýmýný yapýlandýr
                             ADC_CTL_CH0|   // okunacak analog kanal ch0=
                             ADC_CTL_IE|    // adc kesmesi
                             ADC_CTL_END);  // bu adým son adým

    ADCSequenceEnable(ADC0_BASE,3); // ss3 sequencer ýný etkinleþtir
    ADCIntClear(ADC0_BASE,3);       // ADC kesme bayraklarýný temizle

}

uint32_t ADC_oku(void){

    uint32_t sonuc=0;

    ADCIntClear(ADC0_BASE,3);

    ADCProcessorTrigger(ADC0_BASE,3);   // ölçümü baþlat

    while(!ADCIntStatus(ADC0_BASE,3,false));  // ADC ölçümü bitene kadar bekle

    ADCSequenceDataGet(ADC0_BASE,3,&sonuc);   // adc ölçüm sonucunu sonuc deðiþkenine yaz

    return sonuc;

}

void UART_baslat(void){

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA));
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0));

    GPIOPinConfigure(GPIO_PA0_U0RX);     //
    GPIOPinConfigure(GPIO_PA1_U0TX);

    GPIOPinTypeUART(GPIO_PORTA_BASE,GPIO_PIN_0|GPIO_PIN_1);
    UARTConfigSetExpClk(UART0_BASE,
                         SysCtlClockGet(),
                         115200,                 // baud rate hýzý
                         UART_CONFIG_WLEN_8|     // gönderilecek her karakter(veri) 8 bit
                         UART_CONFIG_STOP_ONE|   // her veri karakterinden sonra 1 stop biti gönderilir
                         UART_CONFIG_PAR_NONE);  // parity biti kullanýlmayacaðýný belirtir
    UARTEnable(UART0_BASE);

}

void komut_yaz(uint8_t komut){

    uint8_t ust_komut=0,alt_komut=0;

    ust_komut=komut & 0b11110000;
    alt_komut=(komut<<4) & 0b11110000;

    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,ust_komut | LCD_E);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,ust_komut);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,alt_komut | LCD_E);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,alt_komut);
    bekle_ms(1);

}

void veri_yaz(uint8_t veri){

    uint8_t ust_komut=0,alt_komut=0;

    ust_komut=veri & 0b11110000;
    alt_komut=(veri<<4) & 0b11110000;

    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,ust_komut | LCD_E|LCD_rs);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,ust_komut|LCD_rs);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,alt_komut | LCD_E|LCD_rs);
    bekle_us(1);
    GPIOPinWrite(GPIO_PORTB_BASE, LCD_data | LCD_E | LCD_rs,alt_komut|LCD_rs);
    bekle_ms(1);


}


void konuma_git(uint8_t satir,uint8_t sutun){

    uint8_t a=0;

    if (satir==1)a=0x80;
    else if(satir==2)a=0xC0;

    komut_yaz(a|(sutun-1));


}
