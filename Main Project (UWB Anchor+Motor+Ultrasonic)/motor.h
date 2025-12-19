#ifndef MOTOR_H_
#define MOTOR_H_

#include <stdint.h>
#include <TM4C123GH6PM.h>

/*
 * Motors are driven by PWM1 on Port F:
 *  PF1 -> M1PWM5 (left side – can drive both left wheels)
 *  PF2 -> M1PWM6 (right side)
 *  PF3 -> M1PWM7 (right side, second motor if used)
 *
 * You can tie both left wheels' signal wires to PF1,
 * and both right wheels' signal wires to PF2 (and/or PF3).
 */

void motor_init(void);

/* Basic motions */
void forward(void);
void backward(void);
void turnleft(void);
void turnright(void);
void stop(void);

/* Optional test routine */
void wheelTest(void);

#endif  // MOTOR_H_