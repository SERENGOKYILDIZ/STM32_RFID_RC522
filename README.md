# STM32F407 RFID Balance Management System

![STM32F407](https://img.shields.io/badge/STM32F407-Microcontroller-blue) ![MFRC522](https://img.shields.io/badge/MFRC522-RFID_Module-green) ![HAL](https://img.shields.io/badge/STM32_HAL-Library-orange) ![License](https://img.shields.io/badge/License-MIT-yellow)

## 👨‍💻 Author

**Author:** Semi Eren Gökyıldız
- **Email:** [gokyildizsemieren@gmail.com](mailto:gokyildizsemieren@gmail.com)
- **GitHub:** [SERENGOKYILDIZ](https://github.com/SERENGOKYILDIZ)
- **LinkedIn:** [Semi Eren Gökyıldız](https://www.linkedin.com/in/semi-eren-gokyildiz/)

## 📋 Project Overview

This project implements an **RFID-based Balance Management System** using an STM32F407 microcontroller and an MFRC522 (RC522) RFID module. The system allows users to interact with MIFARE 1K RFID cards for balance operations via UART commands. It supports reading the current balance, loading funds ('Y' command), and withdrawing funds ('C' command) from Block 4 of the card's memory.

The system uses a custom, non-blocking RC522 library built on top of the STM32 HAL Library, ensuring efficient communication without blocking the main loop. UART polling is employed for command parsing, avoiding interrupts for simplicity and reliability.

### Key Capabilities
- 🔍 **Card Detection & Authentication**: Detects MIFARE cards, performs anticollision, and authenticates sectors.
- 💰 **Balance Management**: Reads, loads, and withdraws balance from Block 4.
- 📡 **UART Interface**: Polls for commands at 115200 baud rate.
- ⚡ **Non-Blocking Operations**: Ensures responsive system behavior.

## 🔌 Hardware Connections

The system utilizes SPI1 for communication with the MFRC522 module. Below is the pinout table for the STM32F407 connections:

| STM32F407 Pin | MFRC522 Pin | Description                  |
|---------------|-------------|------------------------------|
| PA5          | SCK        | SPI Clock                    |
| PA6          | MISO       | Master In Slave Out          |
| PA7          | MOSI       | Master Out Slave In          |
| PC4          | CS         | Chip Select (SPI NSS)        |
| GPIO (e.g., PC5) or 3.3V | RST   | Reset Pin (can be tied to 3.3V) |

### ⚠️ Critical Warning
**The MFRC522 module operates strictly at 3.3V. Applying 5V to any pin will permanently damage the module.** Ensure your power supply and all connections are at 3.3V. Double-check your wiring before powering on the system.

## ✨ Features

- **Custom RC522 Library**: A lightweight, non-blocking implementation for MFRC522 operations, including register read/write, CRC calculation, and authentication.
- **UART Command Parsing**: Polls UART2 for incoming commands without using interrupts, allowing seamless integration with the main loop.
- **Sector Authentication**: Implements MIFARE authentication (Type A) for secure access to card sectors.
- **CRC Calculation**: Automatic CRC computation for data integrity during read/write operations.
- **Error Handling**: Robust status checking for SPI transactions and card operations.
- **Modular Design**: Clean separation of RC522 functions, GPIO initialization, and UART handling.

## 🚀 Usage & Commands

Connect a serial terminal (e.g., PuTTY, Arduino Serial Monitor) to the STM32F407's UART2 at **115200 baud rate, 8 data bits, no parity, 1 stop bit**.

The system continuously polls for UART input and checks for RFID cards. Upon startup, it initializes the RC522 module and prints the version register.

### Commands
- **'Y' or 'y'**: Load 50 units to the card's balance (Block 4).
- **'C' or 'c'**: Withdraw 10 units from the card's balance (Block 4), if sufficient funds are available.
- **No Command**: Simply read and display the current balance from Block 4.

### Example Workflow
1. Power on the system. The console will display: `<--- The system has started! --->` and the RC522 version (e.g., `RC522 Versiyon: 0x92`).
2. Send 'Y' via serial: The system enters load mode and waits for a card.
3. Present an RFID card: If authenticated, 50 units are added, and the new balance is displayed.
4. Send 'C' for withdrawal: Similar process, deducting 10 units if balance allows.
5. Without commands, presenting a card displays the current balance.

### Code Snippet: UART Command Logic
```c
// In main.c, within the while(1) loop
if (HAL_UART_Receive(&huart2, &rx_data, 1, 10) == HAL_OK) {
    if (rx_data == 'Y' || rx_data == 'y') { 
        type_process = 1; 
        UART2_Printf("\r\n[MOD] WITHDRAW (50 TL). Please scan your card...\r\n"); 
    }
    else if (rx_data == 'C' || rx_data == 'c') { 
        type_process = 2; 
        UART2_Printf("\r\n[MOD] TOP-UP (10 TL). Please scan your card...\r\n"); 
    }
}

// Card processing logic follows...
if (RC522_Check(cardID) == RC522_OK) {
    // Authentication and balance operations
}
```

## 🔧 Important Technical Notes & Troubleshooting

### SPI Baudrate Configuration
The SPI1 prescaler must be set to 16 (84 MHz / 16 = 5.25 MHz) to stay safely within the MFRC522's maximum SPI speed of 10 MHz. A prescaler of 8 (10.5 MHz) is out of spec and will cause the RC522 version register to return `0x00`, indicating communication failure. In `MX_SPI1_Init()`, ensure:
```c
hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;  // Or _8
```
Failure to do so will cause the RC522 version register to return `0x00`, indicating communication failure.

### Authentication Sequence
For secure operations, follow this sequence:
1. **Request & Anticollision**: Use `RC522_Check()` to detect and get the card ID.
2. **Select Tag**: Call `RC522_SelectTag(cardID)` before authentication.
3. **Authenticate**: Use `RC522_Auth(PICC_AUTHENT1A, block, key, cardID)` for sector access.
4. **Read/Write**: Perform operations on authenticated blocks.
5. **Stop Crypto**: Call `RC522_StopCrypto()` after operations to free the module for the next card.

Omitting `RC522_SelectTag` or failing to call `RC522_StopCrypto` can cause authentication failures or module lockups.

### Additional Tips
- **Power Supply**: Use a stable 3.3V supply. Noise or voltage drops can cause erratic behavior.
- **Antenna Tuning**: Ensure the MFRC522 antenna is properly tuned for optimal read range.
- **Debugging**: Monitor UART output for status messages. Use an oscilloscope to verify SPI signals if issues persist.
- **Library Dependencies**: Relies on STM32F4xx HAL Library. Ensure all HAL modules (SPI, UART, GPIO) are initialized correctly.

## 📁 Project Structure
```
STM32_RC522/
├── Core/
│   ├── Inc/
│   │   └── main.h
│   └── Src/
│       └── main.c          # Main application logic
├── Drivers/
│   ├── CMSIS/              # ARM CMSIS headers
│   ├── RC522/              # Custom RC522 library
│   │   ├── Inc/
│   │   │   └── RC522.h
│   │   └── Src/
│   │       └── RC522.c
│   └── STM32F4xx_HAL_Driver/  # HAL drivers
├── build/                  # Build artifacts
├── CMakeLists.txt          # CMake configuration
├── STM32F407XX_FLASH.ld    # Linker script
└── startup_stm32f407xx.s   # Startup code
```

## 🛠️ Building & Flashing
1. Install STM32CubeIDE or use CMake with ARM GCC toolchain.
2. Configure the project for STM32F407VG.
3. Build using CMake: `cmake -S . -B build && cmake --build build`.
4. Flash via ST-Link or your preferred programmer.

## 📜 License
This project is licensed under the MIT License. See the LICENSE file for details.