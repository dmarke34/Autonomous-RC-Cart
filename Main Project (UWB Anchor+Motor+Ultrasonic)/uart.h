#ifndef UART_H_
#define UART_H_

#include <stdint.h>
#include <TM4C123GH6PM.h>

/* Clock */
void Clock_Use16MHz(void);

/* UART0 (PC side, PA0/PA1, virtual COM over USB)
void UART0_Init(void);
void UART0_Tx(char c);
unsigned char UART0_Rx(void);          // non-blocking
void UART0_TxString(const char *s);
void UART0_TxUInt(uint32_t value);     // print unsigned int in decimal
*/

/* UART1 (NodeMCU side, PB0/PB1) */
void UART1_Init(void);
void UART1_Tx(char c);
unsigned char UART1_Rx(void);          // non-blocking

/* Misc */
void delayMs1(int n);

#endif  // UART_H_