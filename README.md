# STM32F446RE FreeRTOS + CAN Loopback CLI

This project demonstrates an industrial-grade embedded software framework for the **STM32F446RE** microcontroller using **FreeRTOS**.  
It implements a multitasking setup that integrates **CAN communication**, **UART CLI**, and **RTOS-based logging**, forming the foundation for more advanced industrial or IoT edge systems.

---

## Project Overview

This firmware simulates an industrial edge node capable of handling concurrent real-time tasks and inter-task communication.  
It is developed entirely in **STM32CubeIDE** with **HAL drivers** and **FreeRTOS**, featuring:

- CAN bus communication in loopback mode (no transceiver required)  
- Command Line Interface (CLI) over UART (`help`, `status`, `can tx <id> <8 bytes>`)  
- RTOS message queues for separation between logging, CLI, and CAN handling  
- FreeRTOS task structure for scalability and maintainability  
- Real-time logging system via UART

---

## System Architecture

| Component | Function |
|------------|-----------|
| **FreeRTOS Tasks** | Multiple tasks for heartbeat, logger, CAN RX, and CLI |
| **UART Interface** | Provides command-line interface via USB Virtual COM |
| **CAN Peripheral** | Configured for loopback testing at ~500 kbps |
| **Message Queues** | Safely pass log messages and CAN frames between tasks |
| **HAL & CMSIS** | Abstract hardware access and system-level configuration |

---

## Task Overview

| Task Name | Purpose | Priority |
|------------|----------|-----------|
| **LoggerTask** | Centralized UART logging using message queue | Above Normal |
| **CliTask** | Parses and executes commands from UART input | Normal |
| **CanRxTask** | Handles CAN message reception via ISR queue | Above Normal |
| **HeartbeatTask** | (Optional) LED/status signaling | Below Normal |

---

## Command-Line Interface (UART)

Connect to the **ST-Link Virtual COM Port** (115200 8-N-1) using any serial terminal such as **CoolTerm** or **PuTTY**.

**Available commands:**
help - Show available commands
status - Display memory, stack, and CAN statistics
can tx <id> <8B> - Transmit CAN frame with 8 hex bytes

Loopback mode ensures the message is received back and printed by the CAN RX task.

---

## Testing Notes

- Mode: `CAN_MODE_LOOPBACK` (no physical transceiver required)  
- Verified using **CoolTerm** via UART  
- Working CAN message queue and logging confirmed  
- Demonstrates reliable inter-task communication under FreeRTOS

---
This project provides a foundation for:

- CAN-based networked sensor nodes  
- Industrial edge data collectors  
- Embedded AI integration (TinyML / TensorFlow Lite Micro)  
- Smart actuator or sensor hubs with fault-tolerant RTOS architecture

---

## Requirements

- **Hardware:** STM32 Nucleo-F446RE  
- **Software:** STM32CubeIDE ≥ 1.15.0  
- **RTOS:** FreeRTOS (CMSIS-OS v2)  
- **Interface:** USB (ST-Link Virtual COM Port @ 115200 baud)

---

## Author

**ING Laith Alarmouti**  
Embedded Systems & AI Engineer 

