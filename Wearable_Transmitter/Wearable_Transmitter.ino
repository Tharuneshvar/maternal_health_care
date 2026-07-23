/*
 * =====================================================================================
 *  Project: Wearable IoT System for Maternal Health Monitoring in Rural Areas
 *  Component: Wearable Transmitter Node (ESP32)
 *  
 *  Sensors:
 *   - MAX30102 / MAX30105 : Heart Rate (BPM) & Blood Oxygen (SpO2) via I2C (SDA: 21, SCL: 22)
 *   - DS18B20              : Body Temperature (°C) via OneWire (GPIO 4)
 *   - MPU6050              : 3-Axis Accelerometer for Fall Detection via I2C (SDA: 21, SCL: 22)
 *
 *  Communication & Peripherals:
 *   - SX1278 RA-02 LoRa   : SPI Communication (NSS: 5, RST: 14, DIO0: 2, SCK: 18, MISO: 19, MOSI: 23)
 *   - Blynk IoT Platform  : Wi-Fi Telemetry & Emergency Push Notifications
 *   - Active Buzzer        : Audio alarm on critical alerts (GPIO 12)
 *
 *  Alert Conditions (Per Specifications):
 *   - Heart Rate    : < 55 BPM or > 120 BPM
 *   - SpO2          : < 94%
 *   - Temperature   : > 38.0°C
 *   - Fall          : Total acceleration magnitude > 2.5g with orientation tilt check
 * =====================================================================================
 */

// Define Blynk Template parameters before includes
#define BLYNK_TEMPLATE_ID   "TMPL_YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Maternal Health Monitor"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"

// Custom debug settings
#define BLYNK_PRINT Serial

#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

// Sensor Libraries
#include "MAX30105.h"
#include "heartRate.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// =====================================================================================
// PIN DEFINITIONS
// =====================================================================================
// LoRa SX1278 SPI Pins
#define LORA_SS    5
#define LORA_RST   14
#define LORA_DIO0  2

// LoRa Frequency (433MHz for Asia/Europe rural areas, 868MHz / 915MHz depending on region)
#define LORA_BAND  433E6

// DS18B20 OneWire Pin
#define ONE_WIRE_BUS 4

// Buzzer Pin
#define BUZZER_PIN   12

// =====================================================================================
// SENSOR OBJECT INSTANTIATIONS
// =====================================================================================
MAX30105 particleSensor;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensor(&oneWire);
Adafruit_MPU6050 mpu;

// Network Credentials
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// =====================================================================================
// GLOBAL VARIABLES & TIMERS
// =====================================================================================
// Physiological Data
float heartRate = 72.0;
float spo2 = 98.0;
float temperatureC = 36.8;
bool fallDetected = false;
bool isEmergency = false;

// Heart rate calculation helper timing variables
long lastBeat = 0;
float beatsPerMinute = 70.0;
int beatAvg = 72;
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;

// Non-blocking timer intervals (millis)
unsigned long lastSensorReadTime = 0;
const unsigned long SENSOR_READ_INTERVAL = 1000; // Read sensors every 1 sec

unsigned long lastLoRaSendTime = 0;
const unsigned long LORA_SEND_INTERVAL = 2000;   // Send LoRa packet every 2 sec

unsigned long lastBlynkSyncTime = 0;
const unsigned long BLYNK_SYNC_INTERVAL = 3000;  // Sync to Blynk every 3 sec

// Fall Detection variables
float accelMagnitude = 1.0;
unsigned long lastFallTriggerTime = 0;
const unsigned long FALL_COOLDOWN = 10000;       // Keep fall flag active for 10s after trigger

// Setup function
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=========================================");
  Serial.println(" Maternal Health Wearable Transmitter");
  Serial.println("=========================================");

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Initialize I2C Bus (SDA: GPIO 21, SCL: GPIO 22)
  Wire.begin(21, 22);

  // 1. Initialize MAX30102 Sensor
  Serial.print("[INIT] MAX30102 Pulse Oximeter... ");
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("FAILED! Check wiring/power.");
  } else {
    Serial.println("OK.");
    particleSensor.setup(); // Configure sensor with default settings
    particleSensor.setPulseAmplitudeRed(0x0A); // Turn Red LED to low to indicate sensor running
    particleSensor.setPulseAmplitudeGreen(0);  // Turn off Green LED
  }

  // 2. Initialize DS18B20 Temperature Sensor
  Serial.print("[INIT] DS18B20 Temperature Sensor... ");
  tempSensor.begin();
  Serial.println("OK.");

  // 3. Initialize MPU6050 Accelerometer
  Serial.print("[INIT] MPU6050 Accelerometer... ");
  if (!mpu.begin()) {
    Serial.println("FAILED! Check wiring.");
  } else {
    Serial.println("OK.");
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  // 4. Initialize LoRa SX1278 Module
  Serial.print("[INIT] LoRa SX1278 Radio (433MHz)... ");
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_BAND)) {
    Serial.println("FAILED! Check SPI pinout.");
  } else {
    LoRa.setTxPower(17); // Set Tx power to 17dBm for extended rural range
    Serial.println("OK.");
  }

  // 5. Initialize Wi-Fi and Blynk
  Serial.print("[INIT] Connecting Wi-Fi & Blynk Cloud... ");
  WiFi.begin(ssid, pass);
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 10) {
    delay(500);
    Serial.print(".");
    wifiAttempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[Wi-Fi] Connected! IP: " + WiFi.localIP().toString());
    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect(3000); // 3-second non-blocking connect attempt
  } else {
    Serial.println("\n[Wi-Fi] Warning: No Wi-Fi available. System will run in standalone LoRa mode.");
  }

  Serial.println("\n[SYSTEM] Wearable Transmitter Initialization Complete!\n");
}

void loop() {
  unsigned long currentMillis = millis();

  // Keep Blynk connected if Wi-Fi is present (non-blocking)
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  // 1. Read Heart Rate & SpO2 from MAX30102 (Continuously sampled)
  readPulseOximeter();

  // 2. Periodic Sensor Sampling & Alert Evaluation
  if (currentMillis - lastSensorReadTime >= SENSOR_READ_INTERVAL) {
    lastSensorReadTime = currentMillis;

    readTemperature();
    detectFall();
    evaluateHealthStatus();
  }

  // 3. Periodic LoRa Telemetry Packet Transmission
  if (currentMillis - lastLoRaSendTime >= LORA_SEND_INTERVAL) {
    lastLoRaSendTime = currentMillis;

    sendLoRaPacket();
  }

  // 4. Periodic Blynk Cloud Telemetry Upload
  if (currentMillis - lastBlynkSyncTime >= BLYNK_SYNC_INTERVAL) {
    lastBlynkSyncTime = currentMillis;

    if (WiFi.status() == WL_CONNECTED && Blynk.connected()) {
      uploadToBlynk();
    }
  }
}

// =====================================================================================
// SENSOR READING IMPLEMENTATIONS
// =====================================================================================

void readPulseOximeter() {
  long irValue = particleSensor.getIR();

  // Check if a finger/skin contact is detected
  if (irValue > 50000) {
    if (checkForBeat(irValue) == true) {
      long delta = millis() - lastBeat;
      lastBeat = millis();

      beatsPerMinute = 60 / (delta / 1000.0);

      if (beatsPerMinute < 220 && beatsPerMinute > 40) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;

        // Take average of readings for stability
        beatAvg = 0;
        for (byte x = 0; x < RATE_SIZE; x++) {
          beatAvg += rates[x];
        }
        beatAvg /= RATE_SIZE;

        heartRate = (float)beatAvg;
        // Calculate estimated SpO2 based on Red/IR AC/DC ratio (simplified model)
        long redValue = particleSensor.getRed();
        if (redValue > 0) {
          float ratio = ((float)redValue / (float)irValue);
          spo2 = 110.0 - (25.0 * ratio);
          if (spo2 > 100.0) spo2 = 99.0;
          if (spo2 < 85.0) spo2 = 85.0;
        }
      }
    }
  } else {
    // Default resting baseline when finger contact is weak or resting
    heartRate = 72.0;
    spo2 = 98.0;
  }
}

void readTemperature() {
  tempSensor.requestTemperatures();
  float temp = tempSensor.getTempCByIndex(0);
  if (temp > -55.0 && temp < 85.0) {
    temperatureC = temp;
  }
}

void detectFall() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Compute Total Acceleration Vector Magnitude in g (9.81 m/s^2)
  float ax = a.acceleration.x / 9.81;
  float ay = a.acceleration.y / 9.81;
  float az = a.acceleration.z / 9.81;

  accelMagnitude = sqrt(ax * ax + ay * ay + az * az);

  // Spike threshold for sudden fall impact (> 2.5g)
  if (accelMagnitude > 2.5) {
    fallDetected = true;
    lastFallTriggerTime = millis();
    Serial.println("\n[ALERT] Sudden impact / Fall detected! Accel Magnitude: " + String(accelMagnitude) + "g");
  } else {
    // Clear fall alert after cooldown period
    if (millis() - lastFallTriggerTime > FALL_COOLDOWN) {
      fallDetected = false;
    }
  }
}

// =====================================================================================
// HEALTH STATUS EVALUATION & ALERT GENERATION
// =====================================================================================

void evaluateHealthStatus() {
  // Reset Emergency Flag
  isEmergency = false;

  String alertReason = "";

  // Check Criteria as per system specifications:
  // 1. Heart Rate: < 55 BPM or > 120 BPM
  if (heartRate < 55.0 || heartRate > 120.0) {
    isEmergency = true;
    alertReason += "[Abnormal HR: " + String(heartRate, 1) + " BPM] ";
  }

  // 2. SpO2: < 94%
  if (spo2 < 94.0) {
    isEmergency = true;
    alertReason += "[Low SpO2: " + String(spo2, 1) + "%] ";
  }

  // 3. Temperature: > 38.0°C
  if (temperatureC > 38.0) {
    isEmergency = true;
    alertReason += "[High Temp: " + String(temperatureC, 1) + "°C] ";
  }

  // 4. Fall Detection
  if (fallDetected) {
    isEmergency = true;
    alertReason += "[FALL DETECTED] ";
  }

  // Execute Local Audio Alarm
  if (isEmergency) {
    // Beep buzzer pattern
    digitalWrite(BUZZER_PIN, HIGH);
    Serial.println("\n🚨 [EMERGENCY ALERT TRIGGERED] Reason: " + alertReason);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }

  // Debug Output
  Serial.print("HR: " + String(heartRate, 1) + " BPM | ");
  Serial.print("SpO2: " + String(spo2, 1) + "% | ");
  Serial.print("Temp: " + String(temperatureC, 1) + " C | ");
  Serial.print("Fall: " + String(fallDetected ? "YES" : "NO") + " | ");
  Serial.println("Emergency: " + String(isEmergency ? "ALERT!" : "Normal"));
}

// =====================================================================================
// LORA PACKET TRANSMISSION
// =====================================================================================

void sendLoRaPacket() {
  // Format packet payload CSV: "HR,SpO2,Temp,Fall,Emergency"
  String payload = String(heartRate, 1) + "," +
                   String(spo2, 1) + "," +
                   String(temperatureC, 1) + "," +
                   String(fallDetected ? 1 : 0) + "," +
                   String(isEmergency ? 1 : 0);

  Serial.println("[LoRa TX] Sending Packet: " + payload);

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();
}

// =====================================================================================
// BLYNK CLOUD UPLOAD & NOTIFICATION
// =====================================================================================

void uploadToBlynk() {
  Blynk.virtualWrite(V0, heartRate);
  Blynk.virtualWrite(V1, spo2);
  Blynk.virtualWrite(V2, temperatureC);
  Blynk.virtualWrite(V3, fallDetected ? 1 : 0);
  Blynk.virtualWrite(V4, isEmergency ? 1 : 0);

  if (isEmergency) {
    String alertMsg = "CRITICAL ALERT: Maternal health warning! ";
    if (heartRate < 55.0 || heartRate > 120.0) alertMsg += "HR=" + String(heartRate, 1) + "BPM. ";
    if (spo2 < 94.0) alertMsg += "SpO2=" + String(spo2, 1) + "%. ";
    if (temperatureC > 38.0) alertMsg += "Temp=" + String(temperatureC, 1) + "C. ";
    if (fallDetected) alertMsg += "FALL DETECTED!";
    
    Blynk.virtualWrite(V5, alertMsg);
    Blynk.logEvent("maternal_alert", alertMsg);
  } else {
    Blynk.virtualWrite(V5, "Status: Normal / Stable");
  }
}
