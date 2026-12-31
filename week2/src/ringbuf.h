#ifndef RINGBUF_H
#define RINGBUF_H

#include <stdint.h>

#define RX_SIZE 64

void rb_put(uint8_t c);   // called from the RX interrupt
int  rb_get(void);        // returns -1 if the buffer is empty

#endif