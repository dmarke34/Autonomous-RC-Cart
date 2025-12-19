#include "deca_spi.h"
#include "TM4C123GH6PM.h"
#include "port.h"

extern void delayUs(int n); // From main.c (need to move or expose)

// CS control - Assuming PA3 from main.c
static void SPI_CS_Low(void) {
  GPIOA->DATA &= ~0x08;
  delayUs(1);
}

static void SPI_CS_High(void) {
  delayUs(1);
  GPIOA->DATA |= 0x08;
  delayUs(1);
}

extern void UART0_puts(char s[]); // Forward declaration

static uint8_t SPI_TransferByte(uint8_t data) {
  volatile int timeout = 0;

  // UART0_puts("SPI: Tx Wait\r\n");
  while ((SSI0->SR & (1 << 1)) == 0) {
    timeout++;
    if (timeout > 100000) {
      // UART0_puts("SPI: Tx Timeout!\r\n");
      break;
    }
  }

  SSI0->DR = data;

  timeout = 0;
  // UART0_puts("SPI: Rx Wait\r\n");
  while ((SSI0->SR & (1 << 2)) == 0) {
    timeout++;
    if (timeout > 100000) {
      // UART0_puts("SPI: Rx Timeout!\r\n");
      break;
    }
  }

  return (uint8_t)SSI0->DR;
}

int32_t writetospi(uint16_t headerLength, const uint8_t *headerBuffer,
                   uint16_t bodylength, const uint8_t *bodyBuffer) {
  SPI_CS_Low();

  for (int i = 0; i < headerLength; i++) {
    SPI_TransferByte(headerBuffer[i]);
  }

  for (uint32_t i = 0; i < bodylength; i++) {
    SPI_TransferByte(bodyBuffer[i]);
  }

  SPI_CS_High();

  return 0;
}

int32_t readfromspi(uint16_t headerLength, uint8_t *headerBuffer,
                    uint16_t readlength, uint8_t *readBuffer) {
  SPI_CS_Low();

  for (int i = 0; i < headerLength; i++) {
    SPI_TransferByte(headerBuffer[i]);
  }

  for (uint32_t i = 0; i < readlength; i++) {
    readBuffer[i] = SPI_TransferByte(0x00); // Dummy byte to read
  }

  SPI_CS_High();

  return 0;
}

int32_t writetospiwithcrc(uint16_t headerLength, const uint8_t *headerBuffer,
                          uint16_t bodyLength, const uint8_t *bodyBuffer,
                          uint8_t crc8) {
  // Trace parameters (optional)
  // UART0_puts("writetospiwithcrc called\r\n");
  return writetospi(headerLength, headerBuffer, bodyLength, bodyBuffer);
}

void setslowrate(void) {
  // UART0_puts("setslowrate called\r\n");
  SSI0->CPSR = 50; // 50MHz/50 = 1MHz (example slow rate)
}

void setfastrate(void) {
  // UART0_puts("setfastrate called\r\n");
  SSI0->CPSR = 4; // 50MHz/4 = 12.5MHz
}
