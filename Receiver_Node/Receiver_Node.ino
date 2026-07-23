/*
 * =====================================================================================
 *  Project: Wearable IoT System for Maternal Health Monitoring in Rural Areas
 *  Component: Receiver Node (ESP32 + 16x2 I2C LCD + Buzzer)
 *  
 *  Peripherals:
 *   - SX1278 RA-02 LoRa   : SPI Communication (NSS: 5, RST: 14, DIO0: 2, SCK: 18, MISO: 19, MOSI: 23)
 *   - 16x2 I2C LCD        : Display telemetry data (SDA: 21, SCL: 22, I2C Address: 0x27)
 *   - Active Buzzer        : Remote audio alarm output (GPIO 12)
 *
 *  Function:
 *   Listens for long-range LoRa telemetry packets from the Wearable Transmitter Node,
 *   parses patient physiological parameters, updates LCD display, and sounds alarm
 *   in critical conditions.
 * =====================================================================================
 */

#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <LiquidCrystal_I2C.h>

// =====================================================================================
// PIN & ADDRESS DEFINITIONS
// =====================================================================================
// LoRa SX1278 SPI Pins
#define LORA_SS    5
#define LORA_RST   14
#define LORA_DIO0  2

// LoRa Frequency (Must match Transmitter frequency, e.g., 433MHz)
#define LORA_BAND  433E6

// Buzzer Pin
#define BUZZER_PIN 12

// 16x2 I2C LCD Setup (Address 0x27 or 0x3F, 16 columns, 2 rows)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// =====================================================================================
// GLOBAL VARIABLES
// =====================================================================================
float heartRate = 0.0;
float spo2 = 0.0;
float temperatureC = 0.0;
bool fallDetected = false;
bool isEmergency = false;

unsigned long lastPacketReceivedTime = 0;
const unsigned long LORA_TIMEOUT = 10000; // 10 seconds signal loss timeout

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=========================================");
  Serial.println(" Maternal Health Receiver Node");
  Serial.println("=========================================");

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // 1. Initialize I2C and LCD
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Maternal Monitor");
  lcd.setCursor(0, 1);
  lcd.print("Receiver Ready");
  delay(2000);

  // 2. Initialize LoRa SX1278 Receiver
  Serial.print("[INIT] LoRa SX1278 Receiver (433MHz)... ");
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_BAND)) {
    Serial.println("FAILED!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("LoRa Init FAIL!");
    while (1); // Halt on hardware failure
  } else {
    Serial.println("OK.");
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Waiting Packet..");
}

void loop() {
  // Check for incoming LoRa packet
  int packetSize = LoRa.parsePacket();

  if (packetSize) {
    String incomingPayload = "";
    while (LoRa.available()) {
      incomingPayload += (char)LoRa.read();
    }

    lastPacketReceivedTime = millis();
    int rssi = LoRa.packetRssi();

    Serial.println("[LoRa RX] Received: " + incomingPayload + " | RSSI: " + String(rssi) + " dBm");

    // Parse CSV Payload: "HR,SpO2,Temp,Fall,Emergency"
    parsePayload(incomingPayload);

    // Update LCD and Alarm State
    updateDisplay();
    handleAlarm();
  }

  // Check signal timeout
  if (millis() - lastPacketReceivedTime > LORA_TIMEOUT && lastPacketReceivedTime != 0) {
    digitalWrite(BUZZER_PIN, LOW); // Mute alarm on lost signal
    lcd.setCursor(0, 0);
    lcd.print("SIGNAL LOST!    ");
    lcd.setCursor(0, 1);
    lcd.print("Check Transmitter");
  }
}

// =====================================================================================
// HELPER FUNCTIONS
// =====================================================================================

void parsePayload(String data) {
  // CSV Format: HR,SpO2,Temp,Fall,Emergency
  int firstComma = data.indexOf(',');
  int secondComma = data.indexOf(',', firstComma + 1);
  int thirdComma = data.indexOf(',', secondComma + 1);
  int fourthComma = data.indexOf(',', thirdComma + 1);

  if (firstComma != -1 && secondComma != -1 && thirdComma != -1 && fourthComma != -1) {
    heartRate = data.substring(0, firstComma).toFloat();
    spo2 = data.substring(firstComma + 1, secondComma).toFloat();
    temperatureC = data.substring(secondComma + 1, thirdComma).toFloat();
    fallDetected = (data.substring(thirdComma + 1, fourthComma).toInt() == 1);
    isEmergency = (data.substring(fourthComma + 1).toInt() == 1);
  }
}

void updateDisplay() {
  lcd.clear();

  if (isEmergency) {
    // Row 0: Specific Critical Reason
    lcd.setCursor(0, 0);
    if (fallDetected) {
      lcd.print("🚨 FALL DETECTED!");
    } else if (heartRate < 55.0 || heartRate > 120.0) {
      lcd.print("🚨 ABNORMAL HR!  ");
    } else if (spo2 < 94.0) {
      lcd.print("🚨 LOW SPO2!     ");
    } else if (temperatureC > 38.0) {
      lcd.print("🚨 HIGH FEVER!   ");
    } else {
      lcd.print("🚨 EMERGENCY!    ");
    }

    // Row 1: Vital Stats summary
    lcd.setCursor(0, 1);
    lcd.print("H:" + String((int)heartRate) + " O2:" + String((int)spo2) + "% T:" + String(temperatureC, 1));
  } else {
    // Normal Display State
    // Line 0: "HR: 72  O2: 98%"
    lcd.setCursor(0, 0);
    lcd.print("HR:" + String((int)heartRate) + "  O2:" + String((int)spo2) + "%");

    // Line 1: "T:36.8C  ST:NORMAL"
    lcd.setCursor(0, 1);
    lcd.print("T:" + String(temperatureC, 1) + "C ST:NORMAL ");
  }
}

void handleAlarm() {
  if (isEmergency) {
    // Intermittent Audio Beep Alarm for Receiver Node
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }
}
