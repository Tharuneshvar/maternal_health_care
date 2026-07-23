# Blynk IoT Platform Setup Guide

This guide outlines the step-by-step procedure to set up the **Blynk 2.0 Cloud Platform** and Mobile Application for the Maternal Health Monitoring System.

---

## Step 1: Create a Blynk Account & Template

1. Register or log in to the [Blynk Cloud Web Console](https://blynk.cloud/).
2. Navigate to **Developer Zone** -> **Templates**.
3. Click **+ New Template**:
   - **Name**: `Maternal Health Monitor`
   - **Hardware**: `ESP32`
   - **Connection Type**: `WiFi`
4. Copy the generated code header lines from the **Info** tab into your `Wearable_Transmitter.ino`:
   ```cpp
   #define BLYNK_TEMPLATE_ID "TMPLxxxxxx"
   #define BLYNK_TEMPLATE_NAME "Maternal Health Monitor"
   #define BLYNK_AUTH_TOKEN "YourAuthTokenHere"
   ```

---

## Step 2: Datastream Configuration

Navigate to the **Datastreams** tab in your template and configure the following 6 virtual pins:

| Virtual Pin | Datastream Name | Data Type | Min | Max | Unit | Default / Description |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **V0** | Heart Rate | Integer | 0 | 220 | BPM | Live Heart Rate |
| **V1** | Blood Oxygen | Double | 0 | 100 | % | $\text{SpO}_2$ Saturation |
| **V2** | Body Temp | Double | 0 | 50 | °C | Body Temperature |
| **V3** | Fall Alert State | Integer | 0 | 1 | - | 0 = Normal, 1 = Fall |
| **V4** | Emergency LED | Integer | 0 | 1 | - | 0 = Normal, 1 = Emergency |
| **V5** | Status Text | String | - | - | - | Live diagnostic string |

---

## Step 3: Web & Mobile Dashboard Setup

### Mobile App Widgets Layout
Download the **Blynk IoT App** on iOS or Android and add the following widgets:

1. **Heart Rate Gauge**:
   - Datastream: `V0 (Heart Rate)`
   - Color: Green / Red if out of bounds (55–120 BPM)
2. **$\text{SpO}_2$ Gauge**:
   - Datastream: `V1 (Blood Oxygen)`
   - Color: Blue / Red if `< 94%`
3. **Body Temp Value Display**:
   - Datastream: `V2 (Body Temp)`
   - Color: Yellow / Red if `> 38°C`
4. **Fall Indicator (LED / State)**:
   - Datastream: `V3 (Fall Alert State)`
5. **Emergency Status LED**:
   - Datastream: `V4 (Emergency LED)`
6. **Live Telemetry Charts**:
   - Add a SuperChart tracking `V0`, `V1`, and `V2` over time.

---

## Step 4: Events & Emergency Push Notifications

1. In the Web Console, go to **Events** tab.
2. Click **+ Create New Event**:
   - **Event Name**: `maternal_alert`
   - **Event Title**: `Critical Maternal Health Alert!`
   - **Type**: `Critical`
   - **Notification Settings**: Enable **Send Push Notification to Mobile App** and **Email Notification**.
3. When `isEmergency == true`, the ESP32 code automatically executes:
   ```cpp
   Blynk.logEvent("maternal_alert", alertMessage);
   ```
   This immediately sends an alert push notification to doctors and family members even when the app is running in the background.
