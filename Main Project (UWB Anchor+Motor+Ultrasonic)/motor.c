#include "motor.h"
#include "uart.h"   // for delayMs1()

void motor_init(void)
{
    // Enable clock for PWM1 and Port F
    SYSCTL->RCGCPWM |= 0x02;     // PWM1
    SYSCTL->RCGCGPIO |= 0x20;    // Port F

    // Use PWM clock divider: PWM clock = system clock / 16
    SYSCTL->RCC |=  0x00100000;  // USEPWMDIV
    SYSCTL->RCC &= ~0x000E0000;  // clear PWMDIV bits
    SYSCTL->RCC |=  0x00060000;  // PWMDIV = /16

    delayMs1(1);                  // allow PWM clock to stabilize

    // Invert outputs if needed (matches your partner's settings)
    PWM1->INVERT |= 0xE0;        // invert M1PWM5-7 (bits 5-7)

    // ---- PWM1 generator 3: controls PF2 (M1PWM6) and PF3 (M1PWM7) ----
    PWM1->_3_CTL  = 0;           // disable generator 3 during config
    PWM1->_3_GENA = 0x0000080C;  // high at LOAD, low at CMPA match
    PWM1->_3_GENB = 0x0000080C;  // high at LOAD, low at CMPB match

    // With 16 MHz sysclk and PWMDIV=16 ? PWM clock = 1 MHz (1 µs per tick)
    // For 50 Hz: period = 20 ms ? 20,000 ticks
    PWM1->_3_LOAD = 20000 - 1;   // 50 Hz
    PWM1->_3_CMPA = 1500;        // 1.5 ms neutral (if used)
    PWM1->_3_CMPB = 1500;        // 1.5 ms neutral
    PWM1->_3_CTL  = 1;           // enable generator 3

    // ---- PWM1 generator 2: controls PF1 (M1PWM5) ----
    PWM1->_2_CTL  = 0;           // disable generator 2 during config
    PWM1->_2_GENA = 0x0000080C;
    PWM1->_2_GENB = 0x0000080C;
    PWM1->_2_LOAD = 20000 - 1;   // same 50 Hz
    PWM1->_2_CMPA = 1500;        // 1.5 ms neutral (if used)
    PWM1->_2_CMPB = 1500;        // 1.5 ms neutral
    PWM1->_2_CTL  = 1;           // enable generator 2

    // Enable PWM outputs on PF1–PF3 (M1PWM5-7)
    PWM1->ENABLE |= 0xE0;        // bits 5,6,7

    // ---- Port F configuration: PF1-PF3 as PWM pins ----
    GPIOF->DIR   |=  0x0E;       // PF1–3 outputs
    GPIOF->DEN   |=  0x0E;       // digital enable
    GPIOF->AFSEL |=  0x0E;       // alternate function
    GPIOF->PCTL  &= ~0x0000FFF0; // clear PCTL for PF1–3
    GPIOF->PCTL  |=  0x00005550; // set PF1–3 to M1PWM5-7
}

/*
 * wheelTest: simple ramp test to verify motors respond to PWM.
 * Adjust if needed or ignore if you don't use it.
 */
void wheelTest(void)
{
    int pw = 0;

    // ramp up the pulse width
    for (pw = 800; pw < 2200; pw += 50) {
        PWM1->_3_CMPB = pw;  // right side
        PWM1->_2_CMPB = 700; // left side fixed
        delayMs1(20);
    }

    // ramp down the pulse width
    for (pw = 2200; pw > 800; pw -= 50) {
        PWM1->_3_CMPB = pw;   // right side
        PWM1->_2_CMPB = 1650; // left side fixed
        delayMs1(20);
    }
}

/*
 * Motion functions
 *
 * These assume:
 *  - PF1 (M1PWM5) = left side group (both left wheels' signal wires)
 *  - PF2 (M1PWM6) & PF3 (M1PWM7) = right side group
 *
 * Pulse widths (in µs, since PWM clock is 1 MHz):
 *   ~1500 µs = neutral (stop)
 *   <1500 µs = one direction
 *   >1500 µs = opposite direction
 *
 * You might need to tweak 800 / 2000 / 2100 for your specific servos
 * to get clean stop/forward/backward.
 */

void forward(void)
{
    // left side: 2000 µs, right side: 800 µs
    PWM1->_3_CMPB = 800;   // right side
		PWM1->_3_CMPA = 800;   // right side
    PWM1->_2_CMPB = 2000;  // left side
    delayMs1(20);
}

void backward(void)
{
    // left side: 800 µs, right side: 2000 µs
    PWM1->_3_CMPB = 2000;  // right side
		PWM1->_3_CMPA = 2000;  // right side
    PWM1->_2_CMPB = 800;   // left side
    delayMs1(20);
}

void turnleft(void)
{
    // both sides one way (spin left)
    PWM1->_3_CMPB = 800;   // right side
		PWM1->_3_CMPA = 800;   // right side
    PWM1->_2_CMPB = 800;   // left side
    delayMs1(20);
}

void turnright(void)
{
    // both sides opposite way (spin right)
    PWM1->_3_CMPB = 2100;  // right side
		PWM1->_3_CMPA = 2100;  // right side
    PWM1->_2_CMPB = 2100;  // left side
    delayMs1(20);
}

void stop(void)
{
    // neutral pulse ~1500 µs, or you can set to 0 for no pulse
    PWM1->_3_CMPB = 0;
		PWM1->_3_CMPA = 0;
    PWM1->_2_CMPB = 0;
}	