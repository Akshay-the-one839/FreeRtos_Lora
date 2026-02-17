# ESP32 LoRa Valve Control System - ESP-IDF v5.x

Complete architectural migration from Arduino framework to native ESP-IDF.

## Project Structure

```
esp32_lora_valve/
├── CMakeLists.txt
├── sdkconfig.defaults
├── partitions.csv
└── main/
    ├── CMakeLists.txt
    ├── main.c
    ├── system_init.c / .h
    ├── gpio_init.c / .h
    ├── uart_init.c / .h
    ├── lora_task.c / .h
    ├── wifi_task.c / .h
    ├── server_task.c / .h
    ├── button_task.c / .h
    ├── storage.c / .h
    └── state_manager.c / .h
```

## Requirements

- ESP-IDF v5.x
- DOIT ESP32 DevKit V1

## Build Instructions

```bash
# Set up ESP-IDF environment
. $HOME/esp/esp-idf/export.sh

# Navigate to project directory
cd esp32_lora_valve

# Configure project
idf.py set-target esp32

# Build project
idf.py build

# Flash to device
idf.py -p /dev/ttyUSB0 flash

# Monitor output
idf.py -p /dev/ttyUSB0 monitor
```

## Hardware Configuration

- TRIGGER_PIN: GPIO 14
- LED_PIN: GPIO 27
- SIG_PIN: GPIO 4
- AUX_PIN: GPIO 18 (LoRa interrupt)
- LORA_TX: GPIO 17
- LORA_RX: GPIO 16
- VOLT_PIN: GPIO 2

## Features

- FreeRTOS multi-task architecture
- Event-driven LoRa communication
- WiFi connectivity with auto-reconnect
- HTTP client for server communication
- NVS storage for configuration
- Button configuration interface
- Mutex-protected shared resources
- ISR-driven interrupt handling

## Tasks

1. **ButtonTask** (Core 0, Priority 1) - Button monitoring and configuration
2. **LoRaRxTask** (Core 1, Priority 3) - LoRa receive (event-driven)
3. **LoRaTxTask** (Core 1, Priority 2) - LoRa transmit
4. **WiFiTask** (Core 0, Priority 2) - WiFi connection management
5. **ServerTask** (Core 0, Priority 2) - HTTP server polling

## Configuration

On first boot or after button reset:
- Hold TRIGGER button for >10 seconds to erase configuration
- System will enter configuration mode
- Configure via serial or custom interface

## Notes

- No Arduino framework dependencies
- Pure ESP-IDF C implementation
- Production-ready code
- Memory-safe with fixed buffers
- Proper FreeRTOS synchronization
