/*
 * Odev 2: Iki butonla kirmizi LED suresini ayarlama (Tiva C LaunchPad)
 *
 *   Kirmizi LED -> PF1 (1 = yanar)
 *   SW1 -> PF4 (ic pull-up, basilinca 0)
 *   SW2 -> PF0 (ic pull-up, basilinca 0, pin kilitli -> once kilit acilir)
 *
 * SW1: sure +100 ms (en fazla 2000), SW2: sure -100 ms (en az 100)
 */
#include <stdint.h>
#include <stdbool.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_gpio.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"

#define KIRMIZI_LED GPIO_PIN_1
#define SW1         GPIO_PIN_4
#define SW2         GPIO_PIN_0
#define ADIM_MS     100
#define MIN_MS      100
#define MAX_MS      2000

volatile uint32_t sure_ms = 500;   // LED'in yanik / sonuk kalma suresi

void bekle_ms(uint32_t ms)
{
    SysCtlDelay((SysCtlClockGet() / 3000) * ms);
}

// Butonlari yoklar. Bir basis = tek adim.
void Butonlari_Kontrol_Et(void)
{
    // ---- SW1: sureyi artir ----
    if (GPIOPinRead(GPIO_PORTF_BASE, SW1) == 0)          // basili mi? (basilinca 0 okunur)
    {
        bekle_ms(20);                                    // ark (bounce) gecsin
        if (GPIOPinRead(GPIO_PORTF_BASE, SW1) == 0)      // hala basiliysa gercek basis
        {
            if (sure_ms < MAX_MS)                        // ust siniri kontrol et
                sure_ms += ADIM_MS;
            while (GPIOPinRead(GPIO_PORTF_BASE, SW1) == 0) {}  // birakilana kadar bekle
            bekle_ms(20);                                // birakirken olusan arki da bekle
        }
    }

    // ---- SW2: sureyi azalt ----
    if (GPIOPinRead(GPIO_PORTF_BASE, SW2) == 0)
    {
        bekle_ms(20);
        if (GPIOPinRead(GPIO_PORTF_BASE, SW2) == 0)
        {
            if (sure_ms > MIN_MS)                        // alt siniri kontrol et
                sure_ms -= ADIM_MS;
            while (GPIOPinRead(GPIO_PORTF_BASE, SW2) == 0) {}
            bekle_ms(20);
        }
    }
}

// ms kadar bekler; beklerken her 10 ms'de butonlari kontrol eder
void Bekle_ve_Dinle(uint32_t ms)
{
    uint32_t i;
    for (i = 0; i < ms / 10; i++)
    {
        bekle_ms(10);
        Butonlari_Kontrol_Et();
    }
}

int main(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_5 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN); // 40 MHz

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) {}

    // PF0 kilidini ac (PF0 NMI pinidir, varsayilan olarak kilitli)
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = GPIO_LOCK_KEY;  // kilit anahtarini yaz
    HWREG(GPIO_PORTF_BASE + GPIO_O_CR) |= SW2;             // PF0 icin degisikligi onayla
    HWREG(GPIO_PORTF_BASE + GPIO_O_LOCK) = 0;              // tekrar kilitle

    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, KIRMIZI_LED);
    GPIOPinTypeGPIOInput(GPIO_PORTF_BASE, SW1 | SW2);
    GPIOPadConfigSet(GPIO_PORTF_BASE, SW1 | SW2, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU); // ic pull-up

    while (1)
    {
        GPIOPinWrite(GPIO_PORTF_BASE, KIRMIZI_LED, KIRMIZI_LED);  // LED yan
        Bekle_ve_Dinle(sure_ms);
        GPIOPinWrite(GPIO_PORTF_BASE, KIRMIZI_LED, 0);            // LED son
        Bekle_ve_Dinle(sure_ms);
    }
}
