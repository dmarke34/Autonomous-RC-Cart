#include "port.h"
#include "TM4C123GH6PM.h"
#include <stddef.h> // For NULL

// Reusing initialization code from main.c
// Need to ensure these don't conflict or are properly integrated

void delayMs(int n) {
  volatile int i, j;
  for (i = 0; i < n; i++)
    for (j = 0; j < 3180; j++) // ~1ms at 16MHz (or adjusted for 50/80MHz)
    {
    }
}

void delayUs(int n) {
  volatile int i, j;
  for (i = 0; i < n; i++)
    for (j = 0; j < 4; j++) // ~1us
    {
    }
}

void spi_peripheral_init(void) {
  SYSCTL->RCGCSSI |= 0x01;  // SSI0
  SYSCTL->RCGCGPIO |= 0x01; // Port A
  delayMs(1);

  // PA2(CLK), PA4(MISO), PA5(MOSI) for SSI0
  GPIOA->AMSEL &= ~0x34;
  GPIOA->AFSEL |= 0x34;
  GPIOA->PCTL &= ~0x00FF0F00;
  GPIOA->PCTL |= 0x00220200;
  GPIOA->DEN |= 0x34;

  // PA3 manual CS (idle HIGH)
  GPIOA->AMSEL &= ~0x08;
  GPIOA->DIR |= 0x08;
  GPIOA->DEN |= 0x08;
  GPIOA->DATA |= 0x08; // CS idle high

  // Configure SSI0
  SSI0->CR1 = 0x00;   // Disable during config
  SSI0->CC = 0x00;    // Use system clock
  SSI0->CPSR = 4;     // Prescaler: 50MHz/4 = 12.5 MHz
  SSI0->CR0 = 0x0007; // SPO=0, SPH=0, Freescale, 8-bit
  SSI0->CR1 |= 0x02;  // Enable SSI0 (master mode)

  delayMs(10);
}

// Static callback variable
static port_dwic_isr_t dw_isr = NULL;

void reset_DWIC(void) {
  // RST on PE4
  SYSCTL->RCGCGPIO |= 0x10; // Enable Port E
  delayMs(1);

  GPIOE->DIR |= 0x10; // PE4 Output
  GPIOE->DEN |= 0x10; // Enable PE4

  // Drive Low to Reset
  GPIOE->DATA &= ~0x10;
  delayMs(2);

  // Float/High to release (DW3000 has internal pull-up?)
  // Better to drive high then input or just drive high
  GPIOE->DATA |= 0x10;
  delayMs(5);
}

void port_set_dwic_isr(port_dwic_isr_t isr) {
  dw_isr = isr;

  // IRQ on PE1
  SYSCTL->RCGCGPIO |= 0x10; // Enable Port E
  delayMs(1);

  GPIOE->DIR &= ~0x02; // PE1 Input
  GPIOE->DEN |= 0x02;  // Enable PE1

  // Interrupt Config (Rising Edge)
  GPIOE->IS &= ~0x02;  // Edge sensitive
  GPIOE->IBE &= ~0x02; // Not both edges
  GPIOE->IEV |= 0x02;  // Rising edge

  GPIOE->ICR |= 0x02; // Clear flag
  GPIOE->IM |= 0x02;  // Unmask interrupt

  // Enable IRQ in molecules (Check datasheet for Port E IRQn)
  // Port E is IRQ 4
  NVIC_EnableIRQ((IRQn_Type)4);
}

void GPIOE_Handler(void) {
  if (GPIOE->RIS & 0x02) {
    if (dw_isr) {
      dw_isr(); // Call SDK ISR
    }
    GPIOE->ICR |= 0x02; // Clear interrupt
  }
}
