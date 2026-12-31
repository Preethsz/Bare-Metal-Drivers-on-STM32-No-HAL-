#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart_init(uint32_t baud);
void uart_putc(char c);                 // blocking transmit
void uart_puts(const char *s);
char uart_getc_blocking(void);          // blocking receive (reads the ring buffer)

#endif