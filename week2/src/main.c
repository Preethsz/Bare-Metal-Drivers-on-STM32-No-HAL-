#include <stdio.h>
#include "uart.h"
#include "ringbuf.h"

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  uart_init(9600);
  printf("UART ready. Type a line and press Enter.\n");

  char line[64];
  uint8_t n = 0;

  while (1) {
    int c = rb_get();                 // read from the ring buffer
    if (c < 0) continue;

    if (c == '\r' || c == '\n') {
      if (n > 0) {
        line[n] = 0;
        printf("\nYou typed: %s\n", line);
        n = 0;
      }
    } else if (n < sizeof(line) - 1) {
      line[n++] = (char)c;
      uart_putc((char)c);             // echo each character as it arrives
    }
  }
}