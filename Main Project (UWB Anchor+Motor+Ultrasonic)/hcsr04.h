#ifndef HCSR04_H_
#define HCSR04_H_

#include <stdint.h>
#include <TM4C123GH6PM.h>

/* HC-SR04 on Port B:
 * PB7 = TRIG (output)
 * PB6 = ECHO (input, 5V -> 3.3V via divider)
 */

void HCSR04_Init(void);
uint32_t HCSR04_GetDistanceCm(void);

#endif  // HCSR04_H_