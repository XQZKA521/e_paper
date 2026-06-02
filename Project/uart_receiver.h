#ifndef __UART_RECEIVER_H
#define __UART_RECEIVER_H

#include <stdint.h>

/* Parsed PC performance metrics */
typedef struct {
    float cpu;
    float mem;
    float dsk;
    float gpu;
    float fps;
    char  time_str[17];  /* "YYYY-MM-DD HH:MM" + null */
    uint8_t valid;       /* incremented each complete frame received */
} pc_metrics_t;

/* Global metric storage - written by parser, read by main loop */
extern volatile pc_metrics_t g_pc_metrics;

/* Set to 1 by parser when a complete END frame is received */
extern volatile uint8_t g_pc_data_ready;

/* Enable UART1 RX interrupt */
void UART_Receiver_Init(void);

/* Non-blocking ring buffer consumer - call from main loop */
void UART_Receiver_Process(void);

#endif /* __UART_RECEIVER_H */
