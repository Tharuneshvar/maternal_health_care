# Wearable IoT System for Maternal Health Monitoring in Rural Areas using LoRa and Blynk

An IoT-based wearable health solution designed to continuously monitor pregnant women in remote and rural regions where access to immediate medical facilities and reliable internet connectivity is limited.

---

## 1. Project Overview

The wearable system continuously measures physiological vital signs—including **Heart Rate (BPM)**, **Blood Oxygen Saturation ($\text{SpO}_2$)**, **Body Temperature (°C)**, and **Sudden Fall / Posture Shifts**—processing them locally via an **ESP32 microcontroller**. 

The system operates on a **dual-channel communication architecture**:
1. **Long Range Radio (LoRa SX1278)**: Transmits vital parameters over several kilometers without requiring Wi-Fi or cellular networks to a local caregiver/clinic receiver node equipped with an LCD display and audio alarm.
2. **Blynk IoT Cloud**: Whenever Wi-Fi is accessible, sensor data is uploaded to Blynk Cloud to allow doctors and remote medical professionals to monitor patient trends, view real-time charts, and receive instant critical push notifications.

---

## 2. System Architecture & Flow

```
                      +---------------------------------------+
                      |         Pregnant Woman Wearable       |
                      +---------------------------------------+
                                          |
        +---------------------------------+---------------------------------+
        |                                 |                                 |
+---------------+                 +---------------+                 +---------------+
|   MAX30102    |                 |    DS18B20    |                 |    MPU6050    |
| Heart & SpO2  |                 |  Body Temp    |                 | Accelerometer |
+-------+-------+                 +-------+-------+                 +-------+-------+
        |                                 |                                 |
        +---------------------------------+---------------------------------+
                                          | (I2C / OneWire)
                                          v
                              +-----------------------+
                              |      ESP32 Node       |
                              +-----------+-----------+
                                          |
                   +----------------------+----------------------+
                   |                                             |
            (When Wi-Fi Available)                       (Always Active)
                   v                                             v
        +---------------------+                       +---------------------+
        |     Blynk Cloud     |                       |    SX1278 LoRa TX   |
        +----------+----------+                       +----------+----------+
                   |                                             | (433MHz Radio)
                   v                                             v
        +---------------------+                       +---------------------+
        |  Doctor Mobile App  |                       |   ESP32 Receiver    |
        |  & Alert Push Notification                  |   + 16x2 LCD        |
        +---------------------+                       |   + Audio Buzzer    |
                                                      +---------------------+
```

---

## 3. Hardware Components

| Component | Purpose | Detailed Spec |
| :--- | :--- | :--- |
| **ESP32 Microcontroller** | Main controller & processing node | Dual-Core 240MHz, Integrated Wi-Fi & Bluetooth |
| **MAX30102** | Pulse Oximetry & Heart Rate Sensor | Photoplethysmogram (PPG) optical sensor via I2C |
| **DS18B20** | Digital Waterproof Body Temp Probe | Precision OneWire digital temperature sensor |
| **MPU6050** | 3-Axis Accelerometer & Gyroscope | Fall detection & posture monitoring via I2C |
| **SX1278 RA-02** | Long Range LoRa Transceiver Module | 433MHz SPI radio module (up to 5–10km rural range) |
| **16x2 I2C LCD** | Receiver Node Visual Display | LCD1602 with PCF8574 I2C interface |
| **Active Buzzer** | Audio Alarm Output | Audible emergency indicator |
| **3.7V LiPo Battery** | Wearable Portable Power | Connected to TP4056 charging & protection circuit |

---

## 4. Alert Conditions & Clinical Thresholds

| Parameter | Normal Range | Critical Alert Threshold | Action Triggered |
| :--- | :--- | :--- | :--- |
| **Heart Rate** | 60 – 100 BPM | **`< 55 BPM` or `> 120 BPM`** | Audio Beep + LoRa Alert Packet + Blynk Push Notification |
| **Blood Oxygen ($\text{SpO}_2$)** | 95% – 100% | **`< 94%`** | Audio Beep + LoRa Alert Packet + Blynk Push Notification |
| **Body Temperature** | 36.5°C – 37.5°C | **`> 38.0°C` (Fever)** | Audio Beep + LoRa Alert Packet + Blynk Push Notification |
| **Fall Detection** | Normal movement | **Vector Magnitude `> 2.5g`** | Instant Emergency Alert |

---

## 5. Software Requirements & Libraries

Install the following libraries in **Arduino IDE** via **Tools -> Manage Libraries...**:

1. `Blynk` by Volodymyr Shymanskyy (v1.2.0 or newer)
2. `LoRa` by Sandeep Mistry (v0.8.0 or newer)
3. `SparkFun MAX3010x Pulse and Proximity Sensor Library` (v1.1.2)
4. `OneWire` by Paul Stoffregen
5. `DallasTemperature` by Miles Burton
6. `Adafruit MPU6050` & `Adafruit Unified Sensor`
7. `LiquidCrystal_I2C` by Frank de Brabander

---

## 6. Repository File Structure

```
Maternal_Health_Project/
├── Wearable_Transmitter/
│   └── Wearable_Transmitter.ino   # ESP32 Transmitter Node Sketch
├── Receiver_Node/
│   └── Receiver_Node.ino         # ESP32 Receiver Node Sketch (LCD + Buzzer)
├── circuit_diagram_and_pinout.md # Wiring diagrams, GPIO table & power specs
├── blynk_setup_guide.md          # Step-by-step Blynk 2.0 & Notification guide
└── README.md                     # Technical Documentation & User Manual
```

---

## 7. How to Compile & Flash (Arduino IDE Instructions)

### 1. Arduino IDE Board Setup
- Open **Arduino IDE** (v2.x or v1.8.x).
- Go to **File -> Preferences**.
- Add the ESP32 board manager URL:
  `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
- Open **Tools -> Board -> Boards Manager**, search for `esp32` by Espressif Systems, and click **Install**.

### 2. Flashing the Transmitter Node
1. Open [Wearable_Transmitter.ino](file:///Users/tharuneshvar/Maternal_Health_Project/Wearable_Transmitter/Wearable_Transmitter.ino).
2. Update Blynk credentials at the top of the file:
   ```cpp
   #define BLYNK_TEMPLATE_ID   "TMPL_YOUR_TEMPLATE_ID"
   #define BLYNK_TEMPLATE_NAME "Maternal Health Monitor"
   #define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"
   char ssid[] = "YOUR_WIFI_SSID";
   char pass[] = "YOUR_WIFI_PASSWORD";
   ```
3. Connect the Wearable ESP32 to your PC via USB.
4. Select **Tools -> Board -> ESP32 Dev Module**.
5. Select the correct COM/TTY Port (**Tools -> Port**).
6. Click **Upload** ($\rightarrow$).

### 3. Flashing the Receiver Node
1. Open [Receiver_Node.ino](file:///Users/tharuneshvar/Maternal_Health_Project/Receiver_Node/Receiver_Node.ino).
2. Connect the Caregiver Receiver ESP32 to your PC via USB.
3. Select **Tools -> Board -> ESP32 Dev Module** and correct Port.
4. Click **Upload** ($\rightarrow$).

---

## 8. Verification & Operational Testing

1. **Powering Up**:
   - Power both nodes. The Wearable node will initialize sensors and establish LoRa radio connection.
2. **Normal Telemetry**:
   - The Receiver LCD will display `HR:XX O2:XX%` on line 1 and `T:XX.XC ST:NORMAL` on line 2.
3. **Emergency Alert Simulation**:
   - Place finger off sensor or tilt/shake the wearable device sharply to trigger fall acceleration (`> 2.5g`).
   - The Wearable node buzzer sounds immediately.
   - The LoRa emergency packet triggers the Receiver LCD to flash `🚨 FALL DETECTED!` or `🚨 ABNORMAL HR!`.
   - If Wi-Fi is connected, a Blynk mobile push notification is sent instantly to mobile devices.
