Lesson 3.7 – UART Command Parser and Feedback

Objective: 
Implement a text-based UART command parser that receives complete commands through UART interrupts and a ring buffer, processes them, validates input and provides feedback using UART DMA.

Implemented Features:

1. Text-Based Command Processing
   - `LED ON` – Turns the onboard LED ON.
   - `LED OFF` – Turns the onboard LED OFF.
   - `PWM 25` – Sets PWM brightness to 25%.
   - `PWM 50` – Sets PWM brightness to 50%.
   - `PWM 75` – Sets PWM brightness to 75%.
   - `PWM 100` – Sets PWM brightness to 100%.

2. Command Parsing
   - Uses `strcmp()` to compare complete LED commands.
   - Uses `strncmp()` to identify PWM commands.
   - Uses `strtol()` to convert PWM values from text into numbers.

3. Input Validation
   - Accepts PWM values between 0 and 100.
   - Rejects invalid numeric input and values outside the permitted range.
   - Detects command-buffer overflow and discards incomplete oversized commands.

4. UART Command Feedback
   - Sends confirmation when LED commands are processed.
   - Reports the selected PWM brightness.
   - Returns error messages for invalid brightness values and unknown commands.
   - Uses UART DMA for transmitting responses.

Example Command Responses:

| Command    | Expected response |
|---         |---                |
| `LED ON`   | LED turned ON |
| `LED OFF`  | LED turned OFF |
| `PWM 50`   | PWM brightness set to 50% |
| `PWM 150`  | Error: brightness must be between 0 and 100 |
| `ABC`      | Error: unknown command |

Key Engineering Concepts:
- UART interrupt-based reception.
- Ring buffer communication.
- C strings and string manipulation.
- Command parsing and input validation.
- UART DMA transmission.
- Separation of communication handling and application logic.

Build Verification:Successful compilation with 0 errors and 0 warnings.
