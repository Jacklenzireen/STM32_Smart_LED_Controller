 Lesson 3.6 – UART Reception Using a Ring Buffer

Objective
Improve UART interrupt-based reception by using a ring buffer to store incoming data until the main loop is ready to process it.

Configuration
- UART peripheral: USART1
- TX pin: PA9
- RX pin: PA10
- Baud rate: 115200
- Data format: 8 data bits, no parity, 1 stop bit (8N1)
- Reception method: Interrupt-based
- Ring buffer size: 64 bytes (63 usable characters)

Implementation
- Created a 64-byte UART receive buffer.
- Added `uartRxHead` and `uartRxTail` to track incoming and processed data.
- Used `HAL_UART_Receive_IT()` to receive one byte at a time.
- Updated `HAL_UART_RxCpltCallback()` to store received bytes in the ring buffer and restart reception.
- Processed queued commands in the main loop without blocking.
  
   Buffer Overflow Monitoring

- Added `uartRxOverflowCount` to monitor discarded UART characters.
- When the ring buffer is full, incoming characters are discarded instead of overwriting unread data.
- Each discarded character increments the overflow counter.
- This provides visibility into communication data loss and helps identify buffer capacity or processing-speed issues.
 
 Supported Commands

| Command |        Action                    |

| 1       | Turn the onboard PC13 LED ON     |
| 0       | Turn the onboard PC13 LED OFF    |
| B       | Set PWM brightness on PA6 to 50% |

 Important Notes
- The ring buffer prevents incoming commands from being overwritten while the main loop is busy.
- One buffer position is reserved to distinguish between a full and empty buffer.
- New incoming data is discarded if the buffer is full.
- PC13 is an active-low LED output.
  
 Build Status
Successfully compiled in STM32CubeIDE with *0 errors and 0 warnings*
