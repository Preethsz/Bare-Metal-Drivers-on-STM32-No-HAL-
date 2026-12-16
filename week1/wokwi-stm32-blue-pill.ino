void setup() {
  // 1. Enable clocks BEFORE touching GPIO registers (read-modify-write)
  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPCEN;

  // 2. PC13 = output push-pull, 2 MHz  (MODE=10, CNF=00), pin 13 is in CRH bits 23:20
  GPIOC->CRH &= ~(0xFu << 20);
  GPIOC->CRH |=  (0x2u << 20);
  GPIOC->BSRR = (1u << 13);          // LED off (active-low)

  // 3. PA0 = input with pull-up (CNF=10, MODE=00), then ODR bit = 1 selects pull-up
  GPIOA->CRL &= ~(0xFu << 0);
  GPIOA->CRL |=  (0x8u << 0);
  GPIOA->BSRR = (1u << 0);

  // 4. SysTick: 1 ms tick, processor clock, no interrupt
  SysTick->LOAD = (SystemCoreClock / 1000) - 1;
  SysTick->VAL  = 0;
  SysTick->CTRL = 5;                 // ENABLE | CLKSOURCE
}

void delay_ms(uint32_t ms) {
  while (ms--) {
    while (!(SysTick->CTRL & (1u << 16)));   // wait for COUNTFLAG
  }
}

void loop() {
  uint32_t period = (GPIOA->IDR & 1u) ? 500 : 100;  // button pressed (PA0 low) = fast blink

  GPIOC->BSRR = (1u << (13 + 16));   // LED on
  delay_ms(period);
  GPIOC->BSRR = (1u << 13);          // LED off
  delay_ms(period);
}
