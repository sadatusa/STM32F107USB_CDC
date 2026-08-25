# STM32F103USB_CDC

**AHT15 Temperature & Humidity Sensor Monitoring System with USB CDC Virtual COM Port (VCP), UART Output, Flash EEPROM Persistence, and Hardware Fault Diagnostics.**

---

## 📌 Overview

**STM32F103USB_CDC** is a high-performance bare-metal C project targeting the **STM32F103 (BluePill)** microcontroller. It periodically reads ambient temperature and humidity data from an **AHT15 I2C sensor** and transmits formatted readings simultaneously over:
1. **USB Virtual COM Port (CDC VCP)** (e.g. `COM18`)
2. **Hardware UART1** (`PA9` TX / `PA10` RX at `115200` Baud)

The system includes **emulated EEPROM storage** on internal MCU Flash, **interactive terminal commands** for dynamic sensor calibration offsets, and **hardware wire fault diagnostics**.

---

## ✨ Features

- **Dual-Channel Output**: Real-time sensor telemetry streaming over USB VCP and USART1.
- **Software I2C Driver**: High-reliability bit-banged I2C implementation on `PB6` (SCL) and `PB7` (SDA) with status check (`0x71`) and calibration initialization (`0xE1`).
- **Internal Flash EEPROM Emulation**: Automatically saves and loads Humidity and Temperature offsets to internal MCU Flash Page 63 (`0x0800FC00`) across power cycles and reboots.
- **Interactive Serial Configuration Commands**:
  - **Set Offset (Addition)**: `@@+01.0+01.0\r\n` (Adds +1.0 %RH to Humidity and +1.0 °C to Temperature).
  - **Set Offset (Subtraction)**: `@@-01.0-01.0\r\n` (Subtracts -1.0 %RH from Humidity and -1.0 °C from Temperature).
  - **Query Saved Offsets**: `@@?\r\n` (Prints active offsets saved in Flash).
- **Intelligent Wire Fault Diagnostics**:
  - `Sensor Error (Code 0): SDA Disconnected`
  - `Sensor Error (Code -1): SCL Disconnected`
  - `Sensor Error (Code -2): SDA SCL Disconnected`
  - `Sensor Error (Code -3): SDA SCL Disconnected`
- **Automated ST-LINK Programming**: Integrated CMake post-build step that generates Intel `.hex` files and auto-flashes the STM32 via `STM32CubeProgrammer CLI`.

---

## 🔌 Hardware Pinout & Wiring

| Peripheral | STM32 Pin | Function | Wiring / Notes |
| :--- | :--- | :--- | :--- |
| **AHT15 Sensor** | `PB6` | Software I2C SCL | Connect to AHT15 SCL pin |
| **AHT15 Sensor** | `PB7` | Software I2C SDA | Connect to AHT15 SDA pin |
| **UART1** | `PA9` | USART1 TX | Connect to USB-UART Converter RX (`115200` 8N1) |
| **UART1** | `PA10` | USART1 RX | Connect to USB-UART Converter TX |
| **USB CDC VCP** | `PA11` | USB DM | USB Data Minus |
| **USB CDC VCP** | `PA12` | USB DP | USB Data Plus |
| **HSE Oscillator** | `OSC_IN` / `OSC_OUT` | 8 MHz Crystal | Main System Clock Source |

---

## ⚡ Clock Configuration Architecture

- **HSE Crystal**: `8.0 MHz`
- **PLL Multiplier**: `×9`
- **System Clock (SYSCLK)**: `72.0 MHz`
- **AHB Bus Prescaler**: `1` (`72 MHz`)
- **APB1 Bus Prescaler**: `/2` (`36 MHz`)
- **APB2 Bus Prescaler**: `1` (`72 MHz`)
- **USB Clock Prescaler**: `PLL / 1.5` (**`48.0 MHz`** required for USB CDC enumeration)

---

## 🖥 Terminal Output Demonstration

### Normal Operation
```text
========================================
   STM32F103 AHT15 Temperature & Humidity
   Output: UART1 & USB Virtual COM Port   
   Set Format:  @@+01.0+01.0 / @@-01.0-01.0
   Query Cmd:   @@?
========================================
[CONFIG] Loaded Offsets -> Hum Offset: +1.0 %, Temp Offset: +1.0 degC
[SUCCESS] AHT15 Sensor initialized successfully.
Hum: 46.32 %RH | Temp: 26.85 degC
Hum: 46.30 %RH | Temp: 26.88 degC
Hum: 46.28 %RH | Temp: 26.90 degC
```

### Interactive Commands
```text
@@+02.5+01.5

[CONFIG] Offset Saved to Flash -> Hum Offset: +2.5 %, Temp Offset: +1.5 degC

@@?

[CONFIG] Saved Offsets -> Hum Offset: +2.5 %, Temp Offset: +1.5 degC
```

### Fault Diagnostics Output
```text
Sensor Error (Code 0): SDA Disconnected
Sensor Error (Code -1): SCL Disconnected
Sensor Error (Code -2): SDA SCL Disconnected
```

---

## 🛠 Building and Flashing

### Prerequisites
- **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`)
- **CMake** (v3.20+)
- **Ninja** or **Make**
- **STM32CubeProgrammer CLI** (Installed at default ST path)

### Build Commands
```bash
# 1. Generate CMake build configuration
cmake -B build/Release -G Ninja

# 2. Compile project, generate HEX, and auto-flash target via ST-LINK
ninja -C build/Release
```

---

## 📂 Project Structure

```text
STM32F103USB_CDC/
├── CMakeLists.txt              # CMake build configuration script
├── STM32F103C8TX_FLASH.ld      # Linker script for STM32F103C8 (64KB Flash, 20KB RAM)
├── README.md                   # Project documentation
├── .gitignore                  # Git repository exclusion rules
├── Inc/                        # Application & Peripheral headers
│   ├── aht15.h                 # AHT15 I2C sensor driver header
│   ├── delay.h                 # Microsecond & Millisecond delay utility header
│   ├── usart.h                 # USART1 driver header
│   └── stm32f1xx_hal_conf.h    # ST HAL Driver configuration
├── Src/                        # Application source files
│   ├── main.c                  # Main application entry point & command processor
│   ├── aht15.c                 # Software I2C AHT15 sensor implementation
│   ├── delay.c                 # Non-blocking SysTick microsecond delay driver
│   ├── usart.c                 # USART1 initialization and printf retargeting
│   ├── startup_stm32f103c8tx.s # GCC startup file with vector table entries
│   └── system_stm32f1xx.c      # System initialization
├── Drivers/                    # Official ST HAL Drivers & CMSIS Core
├── USB_DEVICE/                 # ST USB Device CDC Class Middleware & Descriptor Stack
└── cmake/                      # Toolchain definition & build options
```

---

## 📜 License

This project is licensed under the MIT License - see the source files for details.
