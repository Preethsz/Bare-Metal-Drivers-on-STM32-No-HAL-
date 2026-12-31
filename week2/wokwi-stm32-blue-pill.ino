#include <stdio.h>

// ---------- Ring buffer (filled by ISR, read by main code) ----------
#define RX_SIZE 64
volatile uint8_t  rx_buf[RX_SIZE];
volatile uint16_t rx_head = 0;     // ISR writes here
volatile uint16_t rx_tail = 0;     // main code reads here

static inline void rx_put(uint8_t c) {
  uint16_t next = (rx_head + 1) % RX_SIZE;
  if (next != rx_tail) {             // drop the byte if the buffer is full
    rx_buf[rx_head] = c;
    rx_head = next;
  }
}

int uart_read(void) {                // returns -1 if empty
  if (rx_head == rx_tail) return -1;
  uint8_t c = rx_buf[rx_tail];
  rx_tail = (rx_tail + 1) % RX_SIZE;
  return c;
}

// ---------- RX interrupt service routine ----------
extern "C" void uart1_rx_isr(void) {
  uint32_t sr = USART1->SR;
  if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
    rx_put((uint8_t)USART1->DR);     // reading SR then DR clears the flags
  }
}

// ---------- Vector table in RAM (the Arduino core already defines USART1_IRQHandler) ----------
#define VECTOR_COUNT 64
__attribute__((aligned(512))) uint32_t ram_vectors[VECTOR_COUNT];

void relocate_vectors(void) {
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
  GPIOA->CRH |=  (0xAu << 4);        // PA9: alternate-function push-pull (TX)
  GPIOA->CRH &= ~(0xFu << 8);
  GPIOA->CRH |=  (0x8u << 8);        // PA10: input with pull-up (RX)
  GPIOA->BSRR = (1u << 10);

  USART1->BRR = SystemCoreClock / baud;

  relocate_vectors();
  USART1->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
  NVIC_EnableIRQ(USART1_IRQn);
}

void uart_putc(char c) {             // blocking transmit
  while (!(USART1->SR & USART_SR_TXE));
  USART1->DR = c;
}

void uart_puts(const char *s) {
  while (*s) uart_putc(*s++);
}

char uart_getc_blocking(void) {      // blocking receive (reads the ring buffer)
  int c;
  while ((c = uart_read()) < 0);
  return (char)c;
}

extern "C" int _write(int fd, char *ptr, int len) {   // retarget printf
  (void)fd;
  for (int i = 0; i < len; i++) {
    if (ptr[i] == '\n') uart_putc('\r');
    uart_putc(ptr[i]);
  }
  return len;
}

void setup() {
  setvbuf(stdout, NULL, _IONBF, 0);
  uart_init(9600);
  printf("UART ready. Type a line and press Enter.\n");
}

void loop() {
  static char line[64];
  static uint8_t n = 0;

  int c = uart_read();
  if (c < 0) return;

  if (c == '\r' || c == '\n') {
    if (n > 0) {
      line[n] = 0;
      printf("\nYou typed: %s\n", line);
      n = 0;
    }
  } else if (n < sizeof(line) - 1) {
    line[n++] = (char)c;
    uart_putc((char)c);              // echo each character as it arrives
  }
}