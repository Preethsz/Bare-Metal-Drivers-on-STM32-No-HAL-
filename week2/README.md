# Week 2: UART driver (USART1, no HAL)

## What I built
A register-level UART driver for the STM32F103 (Blue Pill) in Wokwi, with no HAL:
- USART1 pin setup (PA9 TX, PA10 RX) and baud rate calculated from SystemCoreClock
- Blocking transmit and receive functions, and printf retargeted through _write()
- An RX interrupt (RXNEIE) feeding a 64-byte ring buffer
- A line echo loop that reads the ring buffer and prints each typed line

## Files
- src/uart.c, src/uart.h: USART1 driver (pin and baud setup, blocking transmit and receive, printf retarget, RX interrupt service routine and vector table relocation)
- src/ringbuf.c, src/ringbuf.h: 64-byte ring buffer filled by the ISR and read by the main code
- src/main.c: prints a prompt, then reads the ring buffer and echoes each typed line
- terminal.png: Wokwi Serial Monitor screenshot
- wokwi-stm32-blue-pill.ino and diagram.json: the single-file version of the same driver that I ran in Wokwi, and its wiring
- wokwi-project.txt: link to the Wokwi project

## Settings
- USART1 at 9600 baud, 8N1
- BRR = SystemCoreClock / baud = 72,000,000 / 9600 = 7500
- PA9: alternate-function push-pull. PA10: input with pull-up.

## Registers used
Source: STM32F103 Reference Manual (RM0008) for RCC, GPIO and USART; Cortex-M3 Programming Manual (PM0056) for NVIC and SCB.

| Register | Address | Bits | Purpose |
|---|---|---|---|
| RCC_APB2ENR | 0x40021018 | IOPAEN (bit 2), USART1EN (bit 14) | Clocks for GPIOA and USART1 |
| GPIOA_CRH | 0x40010804 | bits 7:4 (PA9), bits 11:8 (PA10) | PA9 alternate-function push-pull, PA10 input with pull |
| GPIOA_BSRR | 0x40010810 | BS10 (bit 10) | Sets ODR10 = 1 to select the pull-up on PA10 |
| USART1_BRR | 0x40013808 | all | Baud rate divider |
| USART1_CR1 | 0x4001380C | UE (13), TE (3), RE (2), RXNEIE (5) | Enable USART, transmit, receive, and the receive interrupt |
| USART1_SR | 0x40013800 | TXE (7), RXNE (5), ORE (3) | Transmit register empty, byte received, overrun |
| USART1_DR | 0x40013804 | bits 7:0 | Data in and out (reading SR then DR clears RXNE and ORE) |
| NVIC_ISER1 | 0xE000E104 | bit 5 (IRQ 37) | Enable the USART1 interrupt (through NVIC_EnableIRQ) |
| SCB_VTOR | 0xE000ED08 | all | Points the CPU at my RAM vector table |

## Ring buffer
64 bytes. The ISR writes at head and loop() reads at tail. If the buffer is full, the new byte is dropped.

## Vector table
Wokwi's Arduino core already defines USART1_IRQHandler, so relocate_vectors() copies the vector table into RAM and puts my ISR in the USART1 slot.

## How I tested
- Transmit and printf: the Serial Monitor shows "UART ready. Type a line and press Enter." (see terminal.png).
- Receive: in Wokwi, text typed into the Serial Monitor input box did not reach the chip. I confirmed this with Arduino's own Serial1 echo sketch, which did not echo typed text either. So the receive path and the RX interrupt are written but I could not demonstrate them in this simulator. I plan to verify them on real hardware with a USB-UART adapter, or in Renode.

## Hardest part
The hardest part was getting received characters to show up in Wokwi. Transmit and printf worked straight away, but nothing typed into the Serial Monitor came back. I tried several checks: printing the USART status register and an interrupt counter from loop(), a self-test that triggered the USART1 interrupt in software, and a TX-to-RX loopback wire. Finally I ran a minimal Arduino Serial1 echo sketch with none of my register code, and it also failed to echo typed text. That points to the simulator not delivering typed input to the chip, not to my driver. I could not fix it inside Wokwi, so I kept the full receive, interrupt and ring buffer code and documented that it still needs to be verified on real hardware or in Renode.

## What I learned
I learned how a UART is configured at register level: enabling the USART1 and GPIOA clocks first, setting the PA9 and PA10 pin modes in GPIOA_CRH, and computing BRR from the clock and baud rate. I learned how an RX interrupt works with a ring buffer, where the ISR writes at head and the main loop reads at tail, and why reading SR then DR clears the RXNE flag. I also learned that when the Arduino core already owns an interrupt handler, you can relocate the vector table into RAM and install your own ISR. The most useful habit was isolating the problem with a minimal test before blaming my own code.