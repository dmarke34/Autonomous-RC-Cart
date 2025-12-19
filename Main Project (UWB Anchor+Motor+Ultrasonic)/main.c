/* DWM3000 Single-Sided Two-Way Ranging (SS-TWR)
 *
 * Switch ROLE_INITIATOR to 1 for TAG, 0 for ANCHOR/RESPONDER.
 *
 * Based on Decawave ex_06a_ss_twr_initiator and ex_06b_ss_twr_responder
 */

#define USE_DRV_DW3000
#include "TM4C123GH6PM.h"
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "deca_device_api.h"
#include "deca_interface.h"
#include "deca_spi.h"
#include "port.h"
#include "uart.h"
#include "hcsr04.h"
#include "motor.h"

// --- User Config ---
#define ROLE_INITIATOR 1 // 1 = Initiator (Tag), 0 = Responder (Anchor)

// --- Defines ---
#define SYS_STATUS_ID 0x44UL
#define SYS_MASK_ID 0x0CUL

// Default antenna delay values for 64 MHz PRF
#define TX_ANT_DLY 16385
#define RX_ANT_DLY 16385

// Frames
static uint8_t tx_poll_msg[] = {0x41, 0x88, 0,   0xCA, 0xDE, 'W',
                                'A',  'V',  'E', 0xE0, 0,    0};
static uint8_t rx_resp_msg[] = {0x41, 0x88, 0,    0xCA, 0xDE, 'V', 'E',
                                'W',  'A',  0xE1, 0,    0,    0,   0,
                                0,    0,    0,    0,    0,    0};
static uint8_t rx_buffer[20];

#define ALL_MSG_COMMON_LEN 10
#define ALL_MSG_SN_IDX 2
#define RESP_MSG_POLL_RX_TS_IDX 10
#define RESP_MSG_RESP_TX_TS_IDX 14
#define RESP_MSG_TS_LEN 4

// Delays (UWB microseconds)
#define POLL_TX_TO_RESP_RX_DLY_UUS 0 // Start RX immediately
#define RESP_RX_TIMEOUT_UUS 5000     // 5ms Timeout
#define POLL_RX_TO_RESP_TX_DLY_UUS                                             \
  1200 // Expect Anchor to reply in 1.2ms (Safe)

// Constants
#define UUS_TO_DWT_TIME 65536
#define SPEED_OF_LIGHT 299792458.0
#define DWT_TIME_UNITS (1.0 / 499.2e6 / 128.0) // ~15.65e-12 s

// --- Hardware Init ---
#define RED_LED (1 << 1)
#define GREEN_LED (1 << 3)
extern void delayMs(int n);

void UART0_init(void) {
  SYSCTL->RCGCUART |= 1;
  SYSCTL->RCGCGPIO |= 0x21;
  UART0->CTL = 0;
  UART0->IBRD = 104;
  UART0->FBRD = 11;
  UART0->CC = 0;
  UART0->LCRH = 0x60;
  UART0->CTL = 0x301;
  GPIOA->DEN = 0x03;
  GPIOA->AFSEL = 0x03;
  GPIOA->PCTL = 0x11;
  delayMs(100);
}

void UART0Tx(char c) {
  while ((UART0->FR & 0x20) != 0)
    ;
  UART0->DR = c;
}

void UART0_puts(char s[]) {
  for (int i = 0; s[i] != '\0'; i++)
    UART0Tx(s[i]);
}

void UART0_TxUInt(uint32_t value)
{
    char buf[11];
    int i = 0;

    if (value == 0) {
        UART0Tx('0');
        return;
    }

    while (value > 0 && i < 10) {
        buf[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i--) {
        UART0Tx(buf[i]);
    }
}

void HW_Init(void) {
  SYSCTL->RCGCGPIO |= (1 << 5) | (1 << 4);
  delayMs(2);
  GPIOF->LOCK = 0x4C4F434B;
  GPIOF->CR |= (RED_LED | GREEN_LED);
  GPIOF->DIR |= (RED_LED | GREEN_LED);
  GPIOF->DEN |= (RED_LED | GREEN_LED);
  GPIOF->DATA &= ~(RED_LED | GREEN_LED);
}

// --- Helpers ---

// Prototypes for missing API functions
extern uint32_t dwt_read32bitreg(uint32_t reg);
extern void dwt_write32bitreg(uint32_t reg, uint32_t val);
extern void dwt_readrxtimestamp(uint8_t *timestamp, uint8_t segment);
extern uint32_t dwt_readrxtimestamplo32(uint8_t segment);
extern uint32_t dwt_readtxtimestamplo32(void);
extern int16_t dwt_readclockoffset(void);

uint64_t get_rx_timestamp_u64(void) {
  uint8_t ts_tab[5];
  uint64_t ts = 0;
  dwt_readrxtimestamp(ts_tab, 0); // Fixed argument
  for (int i = 4; i >= 0; i--) {
    ts <<= 8;
    ts |= ts_tab[i];
  }
  return ts;
}

void final_msg_get_ts(const uint8_t *ts_field, uint32_t *ts) {
  *ts = 0;
  for (int i = 0; i < RESP_MSG_TS_LEN; i++) {
    *ts += ts_field[i] << (i * 8);
  }
}

void final_msg_set_ts(uint8_t *ts_field, uint64_t ts) {
  for (int i = 0; i < RESP_MSG_TS_LEN; i++) {
    ts_field[i] = (uint8_t)ts;
    ts >>= 8;
  }
}

// --- Helpers ---
void print_val(unsigned int val) {
  char s[10];
  int i = 0;
  if (val == 0) {
    UART0Tx('0');
    return;
  }
  while (val > 0) {
    int d = val % 10;
    if (d < 10)
      s[i++] = d + '0';
    else
      s[i++] = d - 10 + 'A';
    val /= 10;
  }
  for (int j = i - 1; j >= 0; j--)
    UART0Tx(s[j]);
}

// --- Main ---

void wakeup_device_with_io(void) {}
static struct dwt_spi_s my_spi = {.readfromspi = readfromspi,
                                  .writetospi = writetospi,
                                  .writetospiwithcrc = writetospiwithcrc,
                                  .setslowrate = setslowrate,
                                  .setfastrate = setfastrate};
static struct dwt_driver_s *drivers[1];
static struct dwt_probe_s my_probe = {.dw = NULL,
                                      .spi = (void *)&my_spi,
                                      .wakeup_device_with_io =
                                          wakeup_device_with_io,
                                      .driver_list = NULL,
                                      .dw_driver_num = 1};

int main(void) {
	char cmd;
    uint32_t US_dist, d_raw;
    bool obstacleTooClose = false;

    // Set system clock to 16 MHz PIOSC
    Clock_Use16MHz();

    // Init peripherals
    HW_Init();
    UART0_init();       // PC debug (PuTTY, 9600)
    UART1_Init();       // NodeMCU commands (115200)
    HCSR04_Init();      // Ultrasonic sensor
    motor_init();       // PWM motors on PF1–PF3

    stop();             // start safe
    delayMs(10);

    UART0_puts("TM4C + HC-SR04 + NodeMCU + PWM motors READY\r\n");
    
	
  // HW_Init(); // Moved up
  delayMs(100);

#if ROLE_INITIATOR
  UART0_puts("\r\n=== SS-TWR INITIATOR (TAG) ===\r\n");
#else
  UART0_puts("\r\n=== SS-TWR RESPONDER (ANCHOR) ===\r\n");
#endif

  spi_peripheral_init();
  drivers[0] = (struct dwt_driver_s *)&dw3000_driver;
  my_probe.driver_list = drivers;


  if (dwt_probe(&my_probe) != DWT_SUCCESS) {
    UART0_puts("Probe Failed\r\n");
    while (1)
      ;
  }
  if (dwt_initialise(DWT_READ_OTP_ALL) != DWT_SUCCESS) {
    UART0_puts("Init Failed\r\n");
    while (1)
      ;
  }
	

  static dwt_config_t config = {5,
                                DWT_PLEN_128,
                                DWT_PAC8,
                                9,
                                9,
                                1,
                                DWT_BR_6M8,
                                DWT_PHRMODE_STD,
                                DWT_PHRRATE_STD,
                                (129 + 8 - 8)};
  dwt_configure(&config);

  // Config TX/RX
  dwt_setrxantennadelay(RX_ANT_DLY);
  dwt_settxantennadelay(TX_ANT_DLY);

#if ROLE_INITIATOR
  dwt_setrxaftertxdelay(POLL_TX_TO_RESP_RX_DLY_UUS);
  dwt_setrxtimeout(RESP_RX_TIMEOUT_UUS);
#endif

  dwt_setlnapamode(DWT_LNA_ENABLE | DWT_PA_ENABLE);
																

  // Main Loop
  static uint8_t frame_seq_nb = 0;
  bool state=0;

																
  while(1)
    {
			
        // 1) Check for command from NodeMCU (non-blocking)
        cmd = UART1_Rx();
				if(cmd=='0')
					state = 0;
        if (state != 1) {
            UART0_puts("Cmd: ");
            UART0Tx(cmd);
            UART0_puts("\r\n");

            switch (cmd) {
							  case '1':
										state=1;
										break;
                case 'F':
                case 'f':
                    if (!obstacleTooClose) {
                        forward();
                    } else {
                        stop();
                        UART0_puts("Blocked: obstacle within 20 cm\r\n");
                    }
                    break;

                case 'B':
                case 'b':
                    if (!obstacleTooClose) {
                        backward();
                    } else {
                        stop();
                        UART0_puts("Blocked: obstacle within 20 cm\r\n");
                    }
                    break;

                case 'L':
                case 'l':
                    if (!obstacleTooClose) {
                        turnleft();
                    } else {
                        stop();
                        UART0_puts("Blocked: obstacle within 20 cm\r\n");
                    }
                    break;

                case 'R':
                case 'r':
                    if (!obstacleTooClose) {
                        turnright();
                    } else {
                        stop();
                        UART0_puts("Blocked: obstacle within 20 cm\r\n");
                    }
                    break;

                case 'S':
                case 's':
                    stop();
                    break;

                default:
                    // stop();
                    break;
            }
        }
				else
				{
					#if ROLE_INITIATOR

    // --- INITIATOR ---
    // 1. Send Poll
    tx_poll_msg[ALL_MSG_SN_IDX] = frame_seq_nb;
    dwt_writesysstatuslo(DWT_INT_TXFRS_BIT_MASK); // Clear TX event
    dwt_writetxdata(sizeof(tx_poll_msg), tx_poll_msg, 0);
    dwt_writetxfctrl(sizeof(tx_poll_msg), 0, 1);

    dwt_starttx(DWT_START_TX_IMMEDIATE | DWT_RESPONSE_EXPECTED);

    // 2. Wait for RX (Response)
    // Polling wait
    uint32_t status_reg = 0;
    int timeout = 0;
    while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) &
             (DWT_INT_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_TO |
              SYS_STATUS_ALL_RX_ERR))) {
      if (timeout++ > 100000)
        break; // Safety
    };

    frame_seq_nb++;

		double UWB_dist=0;
		
    if (status_reg & DWT_INT_RXFCG_BIT_MASK) {
      dwt_writesysstatuslo(DWT_INT_RXFCG_BIT_MASK);
      uint16_t len = dwt_getframelength(0);
      if (len <= sizeof(rx_buffer)) {
        dwt_readrxdata(rx_buffer, len, 0);
        rx_buffer[ALL_MSG_SN_IDX] = 0; // Mask SN

        if (memcmp(rx_buffer, rx_resp_msg, ALL_MSG_COMMON_LEN) == 0) {
          // Valid Response
          uint32_t poll_tx_ts, resp_rx_ts, poll_rx_ts, resp_tx_ts;
          int32_t rtd_init, rtd_resp;
          float clockOffsetRatio;

          poll_tx_ts = dwt_readtxtimestamplo32();
          resp_rx_ts = dwt_readrxtimestamplo32(0);

          clockOffsetRatio =
              ((float)dwt_readclockoffset()) / (uint32_t)(1 << 26);

          final_msg_get_ts(&rx_buffer[RESP_MSG_POLL_RX_TS_IDX], &poll_rx_ts);
          final_msg_get_ts(&rx_buffer[RESP_MSG_RESP_TX_TS_IDX], &resp_tx_ts);

          rtd_init = resp_rx_ts - poll_tx_ts;
          rtd_resp = resp_tx_ts - poll_rx_ts;

          double tof =
              ((rtd_init - rtd_resp * (1.0f - clockOffsetRatio)) / 2.0) *
              DWT_TIME_UNITS;
          UWB_dist = tof * SPEED_OF_LIGHT;

          char log[64];
          // sprintf does not support floats in some embedded libs, checking
          // integer part if needed Assumed standard libc
          sprintf(log, "Ultra Wide-Band: %d cm\r\n", (int)(UWB_dist * 100));
          UART0_puts(log);
          // GPIOF->DATA ^= GREEN_LED;
        }
      }
    } else {
      UART0_puts("Err: 0x");
      print_val((status_reg >> 24) & 0xFF);
      print_val((status_reg >> 16) & 0xFF);
      print_val((status_reg >> 8) & 0xFF);
      print_val((status_reg) & 0xFF);
      UART0_puts("\r\n");

      dwt_writesysstatuslo(SYS_STATUS_ALL_RX_TO | SYS_STATUS_ALL_RX_ERR);
      // GPIOF->DATA ^= RED_LED;
    }

    delayMs(500);

#else

    // --- RESPONDER ---
    // 1. Enable RX
    dwt_rxenable(DWT_START_RX_IMMEDIATE);

    // 2. Poll for RX
    uint32_t status_reg = 0;
    int timeout = 0;
    while (!((status_reg = dwt_read32bitreg(SYS_STATUS_ID)) &
             (DWT_INT_RXFCG_BIT_MASK | SYS_STATUS_ALL_RX_ERR))) {
      if (timeout++ > 1000000)
        break; // keep alive check
    };

    if (status_reg & DWT_INT_RXFCG_BIT_MASK) {
      dwt_writesysstatuslo(DWT_INT_RXFCG_BIT_MASK); // Clear
      uint16_t len = dwt_getframelength(0);
      if (len <= sizeof(rx_buffer)) {
        dwt_readrxdata(rx_buffer, len, 0);
        rx_buffer[ALL_MSG_SN_IDX] = 0;

        if (memcmp(rx_buffer, tx_poll_msg, ALL_MSG_COMMON_LEN) == 0) {
          // Got Poll
          uint64_t poll_rx_ts = get_rx_timestamp_u64();
          uint32_t resp_tx_time =
              (poll_rx_ts + (POLL_RX_TO_RESP_TX_DLY_UUS * UUS_TO_DWT_TIME)) >>
              8;
          dwt_setdelayedtrxtime(resp_tx_time);

          uint64_t resp_tx_ts =
              (((uint64_t)(resp_tx_time & 0xFFFFFFFEUL)) << 8) + TX_ANT_DLY;

          final_msg_set_ts(&rx_resp_msg[RESP_MSG_POLL_RX_TS_IDX], poll_rx_ts);
          final_msg_set_ts(&rx_resp_msg[RESP_MSG_RESP_TX_TS_IDX], resp_tx_ts);

          rx_resp_msg[ALL_MSG_SN_IDX] = frame_seq_nb;
          dwt_writetxdata(sizeof(rx_resp_msg), rx_resp_msg, 0);
          dwt_writetxfctrl(sizeof(rx_resp_msg), 0, 1);

          int ret = dwt_starttx(DWT_START_TX_DELAYED);
          if (ret == DWT_SUCCESS) {
            // Wait for TX Done
            while (!(dwt_read32bitreg(SYS_STATUS_ID) & DWT_INT_TXFRS_BIT_MASK))
              ;
            dwt_writesysstatuslo(DWT_INT_TXFRS_BIT_MASK);
            frame_seq_nb++;
            UART0_puts("Resp Sent\r\n");
            // GPIOF->DATA ^= GREEN_LED;
          } else {
            UART0_puts("Late TX\r\n");
          }
        }
      }
    } else {
      if (status_reg & SYS_STATUS_ALL_RX_ERR) {
        dwt_writesysstatuslo(SYS_STATUS_ALL_RX_ERR);
        UART0_puts("RX Err\r\n");
      }
    }

#endif
		
		if (!obstacleTooClose && (100*UWB_dist)>150) {
                        forward();
                    } else {
                        stop();
												if(obstacleTooClose)
													UART0_puts("Blocked: obstacle within 20 cm\r\n");
												else
													UART0_puts("Stopped: robot within 5ft of sensor\r\n");
                    }
				}

        // 2) Measure US_dist
        d_raw   = HCSR04_GetDistanceCm();
        US_dist = d_raw * 10;   //  original scaling (tune threshold if needed)

        // 3) Safety logic: stop if obstacle is too close
        if (US_dist > 0 && US_dist <= 20) {   // ~20 cm threshold
            if (!obstacleTooClose) {
                stop();
                UART0_puts("Obstacle too close! Stopping.\r\n");
            }
            obstacleTooClose = true;
        }
				
        else if (US_dist > 25) {
            if (obstacleTooClose) {
                UART0_puts("Path clear, motion allowed.\r\n");
            }
            obstacleTooClose = false;
        }

        UART0_puts("Ultrasonic:: ");
        UART0_TxUInt(US_dist);
        UART0_puts(" cm\r\n");

        delayMs(200);   // ~5 Hz update rate
    }
}
