 Lesson 3.4 – UART Communication Using DMA

Implemented UART transmission using Direct Memory Access (DMA) with the STM32F103C8T6 Blue Pill and STM32 HAL.

DMA Configuration:
- DMA request: USART1_TX.
- Direction: Memory to Peripheral.
- Mode: Normal.
- Priority: Low.
- Memory Increment: Enabled.
- Peripheral Increment: Disabled.
- Memory Data Width: Byte.
- Peripheral Data Width: Byte.

Implementation:
- Configured DMA for USART1 transmission.
- Used `HAL_UART_Transmit_DMA()` to transmit data without requiring the CPU to manage each byte.
- Implemented `HAL_UART_TxCpltCallback()` to detect transmission completion.
- Added a `uartTxComplete` flag to prevent the UART buffer from being overwritten while DMA is transmitting.
- Integrated DMA transmission with the existing ADC monitoring system.
- Maintained periodic UART transmission using `HAL_GetTick()`.

Key Concepts Learned:
- Direct Memory Access (DMA).
- Background data transfer.
- UART and DMA integration.
- DMA transmission completion callbacks.
- Safe buffer management during asynchronous transmission.

Validation:
Project builds successfully with 0 errors and 0 warnings.
