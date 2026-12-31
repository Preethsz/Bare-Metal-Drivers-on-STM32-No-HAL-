#include "ringbuf.h"

static volatile uint8_t  rx_buf[RX_SIZE];
static volatile uint16_t rx_head = 0;   // ISR writes here
static volatile uint16_t rx_tail = 0;   // main code reads here

void rb_put(uint8_t c) {
  uint16_t next = (rx_head + 1) % RX_SIZE;
  if (next != rx_tail) {                // drop the byte if the buffer is full
    rx_buf[rx_head] = c;
    rx_head = next;
  }
}

int rb_get(void) {                      // returns -1 if empty
  if (rx_head == rx_tail) return -1;
  uint8_t c = rx_buf[rx_tail];
  rx_tail = (rx_tail + 1) % RX_SIZE;
  return c;
}