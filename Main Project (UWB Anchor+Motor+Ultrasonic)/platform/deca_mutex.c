#include "deca_device_api.h"
#include "port.h"

void deca_mutex_init(void) {}

pc_mutex deca_mutex_on(void) {
  // __disable_irq(); // Uncomment if using interrupts
  return 0;
}

void deca_mutex_off(pc_mutex p) {
  // __enable_irq(); // Uncomment if using interrupts
}

pc_mutex decamutexon(void) { return deca_mutex_on(); }
void decamutexoff(pc_mutex p) { deca_mutex_off(p); }
