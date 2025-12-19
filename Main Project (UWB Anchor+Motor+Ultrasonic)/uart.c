#include "uart.h"

/* -------- System Clock to 16 MHz PIOSC -------- */
void Clock_Use16MHz(void) {
    SYSCTL->RCC2 |= 0x80000000;   // USERCC2
    SYSCTL->RCC2 |= 0x00000800;   // BYPASS PLL
    SYSCTL->RCC  &= ~0x000007C0;  // Clear XTAL field
    SYSCTL->RCC  |= 0x00000540;   // 16 MHz config (placeholder)
    SYSCTL->RCC2 &= ~0x00000070;  // Select PIOSC
    SYSCTL->RCC  &= ~(1U << 22);  // Disable system divider
    SYSCTL->RCC2 &= ~(1U << 13);  // Keep PLL powered
}

/* -------- UART0 (to PC, PA0/PA1) --------
void UART0_Init(void)
{
    // Enable clocks
    SYSCTL->RCGCUART |= (1U << 0);   // UART0
    SYSCTL->RCGCGPIO |= (1U << 0);   // Port A
    while ((SYSCTL->PRUART & (1U << 0)) == 0) {}
    while ((SYSCTL->PRGPIO & (1U << 0)) == 0) {}

    // PA0 = U0RX, PA1 = U0TX
    GPIOA->AFSEL |= 0x03;
    GPIOA->DEN   |= 0x03;
    GPIOA->PCTL  &= ~0x000000FF;
    GPIOA->PCTL  |=  0x00000011;
    GPIOA->AMSEL &= ~0x03;

    // UART0 @ 115200, 16 MHz
    UART0->CTL  &= ~1U;            // disable UART0
    UART0->IBRD = 8;               // 16e6 / (16*115200) ˜ 8.68
    UART0->FBRD = 44;              // 0.68*64 ˜ 44
    UART0->LCRH = 0x60;            // 8-bit, no parity, 1 stop
    UART0->CC   = 0x0;             // system clock
    UART0->CTL  |= (1U << 0) | (1U << 8) | (1U << 9);  // UARTEN, TXE, RXE
}

void UART0_Tx(char c)
{
    while (UART0->FR & (1U << 5)) {}    // TXFF
    UART0->DR = (uint32_t)c;
}

unsigned char UART0_Rx(void)            // non-blocking
{
    if (UART0->FR & (1U << 4)) {        // RXFE
        return 0;
    }
    return (unsigned char)(UART0->DR & 0xFF);
}

void UART0_TxString(const char *s)
{
    while (*s) {
        UART0_Tx(*s++);
    }
}

void UART0_TxUInt(uint32_t value)
{
    char buf[11];
    int i = 0;

    if (value == 0) {
        UART0_Tx('0');
        return;
    }

    while (value > 0 && i < 10) {
        buf[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i--) {
        UART0_Tx(buf[i]);
    }
}
*/

/* -------- UART1 (to NodeMCU, PB0/PB1) -------- */
void UART1_Init(void)
{
    // Enable clocks
    SYSCTL->RCGCUART |= (1U << 1);   // UART1
    SYSCTL->RCGCGPIO |= (1U << 1);   // Port B
    while ((SYSCTL->PRUART & (1U << 1)) == 0) {}
    while ((SYSCTL->PRGPIO & (1U << 1)) == 0) {}

    // PB0 = U1RX, PB1 = U1TX
    GPIOB->AFSEL |= 0x03;
    GPIOB->DEN   |= 0x03;
    GPIOB->PCTL  &= ~0x000000FF;
    GPIOB->PCTL  |=  0x00000011;
    GPIOB->AMSEL &= ~0x03;

    // UART1 @ 9600, 16 MHz
    UART1->CTL  &= ~1U;            // disable UART1
    UART1->IBRD = 104;
    UART1->FBRD = 11;
    UART1->LCRH = 0x60;            // 8N1
    UART1->CC   = 0x0;             // system clock
    UART1->CTL  |= (1U << 0) | (1U << 8) | (1U << 9);  // UARTEN, TXE, RXE
			
}

void UART1_Tx(char c)
{
    while (UART1->FR & (1U << 5)) {}    // TXFF
    UART1->DR = (uint32_t)c;
}

unsigned char UART1_Rx(void)            // non-blocking
{
    if (UART1->FR & (1U << 4)) {        // RXFE
        return 0;
    }
    return (unsigned char)(UART1->DR & 0xFF);
}

 //-------- Delay (crude ms) --------
void delayMs1(int n)
{
    int i, j;
    for (i = 0; i < n; i++)
        for (j = 0; j < 3180; j++) { }
}
