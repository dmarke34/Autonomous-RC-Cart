#include "port.h"

// Forward declaration of delayMs from main.c or implement locally
// Ideally these should be in port.c and exposed via header
extern void delayMs(int n);

void deca_sleep(unsigned int time_ms) { delayMs(time_ms); }

extern void delayUs(int n);
void deca_usleep(unsigned long time_us) { delayUs(time_us); }

void Sleep(uint32_t Delay) { delayMs(Delay); }
