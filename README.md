  Lesson 3.5 – UART Reception Using Interrupts

Objective: Receive commands from a PC through USART1 and control the onboard LED and PWM brightness.

Configuration:
- USART1 RX: PA10
- USART1 TX: PA9
- Baud rate: 115200
- Data bits: 8
- Parity: None
- Stop bits: 1
- USART1 global interrupt: Enabled

Implemented features:
- `HAL_UART_Receive_IT()` starts interrupt-based UART reception.
- `HAL_UART_RxCpltCallback()` processes received bytes and restarts reception.
- Command `1`: Turns the onboard PC13 LED ON.
- Command `0`: Turns the onboard PC13 LED OFF.
- Command `B`: Sets TIM3 PWM brightness to 50%.
- Main loop processes received commands without continuously polling UART.

Build Status: Successful – 0 errors, 0 warnings.

Skills Practised: UART communication, interrupts, callback functions, command processing, GPIO control, PWM control, and DMA integration.
