#include "hcsr04.h"

/* simple ~1us delay at 16 MHz (tuned roughly) */
static void delay_us(uint32_t us)
{
    volatile uint32_t count;
    while (us--) {
        for (count = 0; count < 5; count++) {
            __NOP();
        }
    }
}

void HCSR04_Init(void)
{
    // Enable Port B clock (may already be enabled, but safe)
    SYSCTL->RCGCGPIO |= (1U << 1);
    while ((SYSCTL->PRGPIO & (1U << 1)) == 0) {}

    // PB7 = TRIG (output), PB6 = ECHO (input)
    GPIOB->DIR  |=  (1U << 7);      // TRIG output
    GPIOB->DIR  &= ~(1U << 6);      // ECHO input
    GPIOB->DEN  |=  (1U << 6) | (1U << 7);
    GPIOB->AFSEL &= ~((1U << 6) | (1U << 7));  // GPIO mode
    GPIOB->AMSEL &= ~((1U << 6) | (1U << 7));  // digital only
}

/* returns distance in cm, or 0 if timeout */
uint32_t HCSR04_GetDistanceCm(void)
{
    uint32_t waitCount = 0;
    uint32_t echoWidth_us = 0;

    // Ensure TRIG low
    GPIOB->DATA &= ~(1U << 7);
    delay_us(2);

    // 10 µs TRIG pulse
    GPIOB->DATA |= (1U << 7);
    delay_us(10);
    GPIOB->DATA &= ~(1U << 7);

    // Wait for ECHO to go high (start)
    waitCount = 0;
    while (((GPIOB->DATA & (1U << 6)) == 0) && (waitCount++ < 30000)) {
        delay_us(1);
    }
    if (waitCount >= 30000) {
        return 0;   // timeout, no echo
    }

    // Measure how long ECHO stays high
    echoWidth_us = 0;
    while ((GPIOB->DATA & (1U << 6)) && (echoWidth_us < 60000)) {
        delay_us(1);
        echoWidth_us++;
    }

    // Distance (cm) ˜ echo_us / 58
    return echoWidth_us / 58;
}