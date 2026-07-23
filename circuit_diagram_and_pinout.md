# Circuit Diagram & Pinout Documentation

This document specifies the exact pin connections, power lines, and passive component requirements for the **Wearable IoT System for Maternal Health Monitoring**.

---

## 1. Wearable Transmitter Node (ESP32)

### Pin Mapping Table

| Component | Pin Label | ESP32 GPIO Pin | Protocol / Function | Notes / Components Required |
| :--- | :--- | :--- | :--- | :--- |
| **MAX30102** | VIN | 3.3V | Power (3.3V) | Decoupling cap 100nF recommended |
| | GND | GND | Ground | |
| | SDA | GPIO 21 | I2C Data | Shares I2C Bus with MPU6050 |
| | SCL | GPIO 22 | I2C Clock | Shares I2C Bus with MPU6050 |
| **MPU6050** | VCC | 3.3V / 5V | Power | Module has onboard 3.3V regulator |
| | GND | GND | Ground | |
| | SDA | GPIO 21 | I2C Data | Shared I2C Bus |
| | SCL | GPIO 22 | I2C Clock | Shared I2C Bus |
| **DS18B20** | VCC | 3.3V / 5V | Power | |
| | GND | GND | Ground | |
| | DQ | GPIO 4 | OneWire Bus | **Mandatory 4.7kΩ Pull-Up Resistor** to VCC |
| **SX1278 LoRa** | VCC | 3.3V | Power | **DO NOT connect to 5V!** (Damages SX1278) |
| | GND | GND | Ground | |
| | NSS / CS | GPIO 5 | SPI Chip Select | |
| | MOSI | GPIO 23 | SPI MOSI | |
| | MISO | GPIO 19 | SPI MISO | |
| | SCK | GPIO 18 | SPI Clock | |
| | RST | GPIO 14 | Reset Pin | |
| | DIO0 | GPIO 2 | Interrupt Pin | |
| **Active Buzzer** | VCC (+) | GPIO 12 | Digital Output | High = Active Beep |
| | GND (-) | GND | Ground | |

---

## 2. Caregiver / Receiver Node (ESP32)

### Pin Mapping Table

| Component | Pin Label | ESP32 GPIO Pin | Protocol / Function | Notes / Components Required |
| :--- | :--- | :--- | :--- | :--- |
| **16x2 I2C LCD** | VCC | 5V | Power | Backlight requires 5V rail |
| | GND | GND | Ground | |
| | SDA | GPIO 21 | I2C Data | Default address `0x27` (or `0x3F`) |
| | SCL | GPIO 22 | I2C Clock | Adjust contrast potentiometer on I2C backpack |
| **SX1278 LoRa** | VCC | 3.3V | Power | **3.3V Only!** |
| | GND | GND | Ground | |
| | NSS / CS | GPIO 5 | SPI Chip Select | |
| | MOSI | GPIO 23 | SPI MOSI | |
| | MISO | GPIO 19 | SPI MISO | |
| | SCK | GPIO 18 | SPI Clock | |
| | RST | GPIO 14 | Reset Pin | |
| | DIO0 | GPIO 2 | Interrupt Pin | |
| **Active Buzzer** | VCC (+) | GPIO 12 | Digital Output | Emergency Audio Alarm |
| | GND (-) | GND | Ground | |

---

## 3. Power Architecture & Battery System

```
                  ┌─────────────────────────────────┐
                  │   3.7V 1200mAh LiPo Battery     │
                  └────────────────┬────────────────┘
                                   │
                                   ▼
                  ┌─────────────────────────────────┐
                  │ TP4056 Battery Charger & Protect│
                  └────────────────┬────────────────┘
                                   │ (5V Boost Output)
                                   ▼
                  ┌─────────────────────────────────┐
                  │   ESP32 Onboard 3.3V LDO        │
                  └──────┬────────────────────┬─────┘
                         │                    │
                   3.3V Rail              5V Rail
                         │                    │
            ┌────────────┼────────────┐       │
            │            │            │       │
            ▼            ▼            ▼       ▼
        MAX30102      MPU6050      SX1278   16x2 LCD
```

### Critical Hardware Wiring Notes:
1. **LoRa SX1278 Power Level**: Never connect the VCC of the SX1278 module to 5V. It operates strictly on **3.3V**. Supply clean, decoupled 3.3V power to ensure maximum RF power stability.
2. **OneWire Pull-Up Resistor**: A **4.7kΩ resistor** must be placed between the **DQ (GPIO 4)** and **VCC (3.3V)** lines of the DS18B20 temperature probe.
3. **I2C Bus Compatibility**: Both MAX30102 and MPU6050 share GPIO 21 (SDA) and GPIO 22 (SCL). Ensure both modules have distinct I2C slave addresses (MAX30102 = `0x57`, MPU6050 = `0x68`).
