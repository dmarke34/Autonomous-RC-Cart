#ifndef PORT_H_
#define PORT_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "TM4C123GH6PM.h"
#include <stdint.h>
#include <string.h>

/* Platform specific types */
#ifndef pc_mutex
typedef int pc_mutex;
#endif

typedef void (*port_dwic_isr_t)(void);

/* Function prototypes */
void port_set_dwic_isr(port_dwic_isr_t isr);
void reset_DWIC(void);
void spi_peripheral_init(void);
void Sleep(uint32_t Delay);

/* Mutex APIs */
void deca_mutex_init(void);
pc_mutex deca_mutex_on(void);
void deca_mutex_off(pc_mutex);

#ifdef __cplusplus
}
#endif

#endif /* PORT_H_ */
