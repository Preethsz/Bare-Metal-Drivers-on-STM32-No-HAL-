# Bare-Metal-Drivers-on-STM32 (No HAL)
Bare-metal peripheral drivers (GPIO, SysTick, UART, I2C) and command shell built from scratch for the STM32F103 using direct register manipulation without HAL or vendor libraries.

## Week 1: GPIO + SysTick

- On-board LED on PC13 (active-low). The button on PA0 selects the blink speed.
- Button not pressed: 500 ms blink. Button pressed: 100 ms blink.
- Wiring: button PA0 to GND. UART (PA9/PA10) and MPU6050 (PB6/PB7) are wired for later weeks.
- Wokwi project: stm32-baremetal-week1

## Registers used

Source: STM32F103 Reference Manual (RM0008) for RCC and GPIO; Cortex-M3 Programming Manual (PM0056) for SysTick.

| Register | Bits | Value | Why |
|---|---|---|---|
| RCC_APB2ENR | IOPAEN (bit 2) | 1 | Enable the GPIOA clock. A peripheral ignores register writes until its clock is on. |
| RCC_APB2ENR | IOPCEN (bit 4) | 1 | Enable the GPIOC clock (PC13 LED). |
| GPIOC_CRH | MODE13 [21:20] | 10 | PC13 as output, 2 MHz max speed. |
| GPIOC_CRH | CNF13 [23:22] | 00 | General-purpose push-pull output. |
| GPIOC_BSRR | BS13 (bit 13) | 1 | Atomically set PC13 high, so the LED is off (active-low). |
| GPIOC_BSRR | BR13 (bit 29) | 1 | Atomically reset PC13 low, so the LED is on. |
| GPIOA_CRL | MODE0 [1:0] | 00 | PA0 as input. |
| GPIOA_CRL | CNF0 [3:2] | 10 | Input with pull-up/pull-down. |
| GPIOA_BSRR | BS0 (bit 0) | 1 | Sets ODR0 = 1, which selects the pull-up (button reads 1 when released). |
| GPIOA_IDR | IDR0 (bit 0) | read | 0 = button pressed (to GND), 1 = released. |
| SysTick->LOAD | [23:0] | SystemCoreClock/1000 - 1 | Reload value so the counter wraps every 1 ms. |
| SysTick->VAL | [23:0] | 0 | Any write clears the counter and COUNTFLAG, so counting starts cleanly. |
| SysTick->CTRL | ENABLE (bit 0) | 1 | Start the counter. |
| SysTick->CTRL | TICKINT (bit 1) | 0 | No interrupt; delay_ms() polls instead. |
| SysTick->CTRL | CLKSOURCE (bit 2) | 1 | Use the processor clock (HCLK). |
| SysTick->CTRL | COUNTFLAG (bit 16) | read | Becomes 1 when the counter reaches 0. Reading CTRL clears it. |

CTRL is written as 0b101 (= 5).

## Design notes

- All register changes use read-modify-write (`&= ~mask`, then `|=`) so other bits are not cleared.
- BSRR is used instead of ODR because it is atomic: no read-modify-write is needed.
- SysTick is reconfigured directly, so Arduino's millis()/delay() are not used.
