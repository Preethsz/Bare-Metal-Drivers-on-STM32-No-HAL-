#include <stdio.h>
#include "stm32f1xx.h"      // register definitions
#include "uart.h"
#include "ringbuf.h"

// ---------- RX interrupt service routine ----------
void uart1_rx_isr(void) {
  uint32_t sr = USART1->SR;
  if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
    rb_put((uint8_t)USART1->DR);       // reading SR then DR clears the flags
  }
}

// ---------- Vector table in RAM ----------
#define VECTOR_COUNT 64
__attribute__((aligned(512))) static uint32_t ram_vectors[VECTOR_COUNT];

static void relocate_vectors(void) {
  uint32_t *old_vectors = (uint32_t *)SCB->VTOR;
  for (int i = 0; i < VECTOR_COUNT; i++) ram_vectors[i] = old_vectors[i];
  ram_vectors[16 + USART1_IRQn] = (uint32_t)&uart1_rx_isr;
  SCB->VTOR = (uint32_t)ram_vectors;
  __DSB();
  __ISB();
}

// ---------- UART driver (USART1, PA9 = TX, PA10 = RX) ----------
void uart_init(uint32_t baud) {
  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;

  GPIOA->CRH &= ~(0xFu << 4);
  GPIOA->CRH |=  (0xAu << 4);          // PA9: alternate-function push-pull (TX)
  GPIOA->CRH &= ~(0xFu << 8);
  GPIOA->CRH |=  (0x8u << 8);          // PA10: input with pull-up (RX)
  GPIOA->BSRR = (1u << 10);

  USART1->BRR = SystemCoreClock / baud;

  relocate_vectors();
  USART1->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
  NVIC_EnableIRQ(USART1_IRQn);
}

void uart_putc(char c) {               // blocking transmit
  while (!(USART1->SR & USART_SR_TXE));
  USART1->DR = c;
}

void uart_puts(const char *s) {
  while (*s) uart_putc(*s++);
}

char uart_getc_blocking(void) {        // blocking receive
  int c;
  while ((c = rb_get()) < 0);
  return (char)c;
}

int _write(int fd, char *ptr, int len) {   // retarget printf
  (void)fd;
  for (int i = 0; i < len; i++) {
    if (ptr[i] == '\n') uart_putc('\r');
    uart_putc(ptr[i]);
  }
  return len;
}