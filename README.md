# 🏠 ESP8266 Smart Dumb Switch Controller

## Overview

This project transforms a standard ESP8266 board into a Wi-Fi–connected smart dump switch controller with a fully customizable web interface.
The onboard server lets you configure daily automatic switch actuation times (e.g., turning off dump power lines every morning) and manually trigger the switch via a button — all from your phone or laptop browser.

Designed with a responsive, mobile-friendly web UI and reliable NTP-based real-time clock sync, this system is meant to serve as a foundation for home automation or facility control systems.

---

## ⚙️ Features

- **Wi-Fi Controlled Web Portal**  
  The ESP8266 hosts its own local web server accessible via your Wi-Fi network.  
  Example: `http://192.168.x.x`

- **Customizable Daily Alarm**  
  Set your preferred trigger time through the web UI (default: 9:15 AM).

- **Accurate NTP Time Sync**  
  Automatically fetches and maintains accurate time using NTP servers (no RTC needed).

- **Servo-Based Actuation**  
  Controls a servo motor connected to a mechanical dump switch (or relay mechanism).  
  The servo moves 0 → 140 → 0 degrees during each actuation cycle.

- **Manual "Test" Button**  
  Instantly test switch movement through the interface.

- **Responsive UI**  
  Optimized for mobile and desktop, clean dark theme, and easy time selection with native HTML5 time picker.

- **Reliable Timing**  
  The system waits for successful NTP sync before performing any action to ensure precise timing every day.

---

## 🧩 Hardware Requirements

| Component | Description |
|-----------|-------------|
| ESP8266 Board | NodeMCU / Wemos D1 Mini / ESP-12E |
| Servo Motor | Standard 5 V servo (e.g., SG90 or MG995) |
| Power Supply | 5 V DC (shared with servo, common GND with ESP8266) |
| Switch Mechanism | Dump switch or any mechanical toggle actuated by servo |

### Wiring

| ESP8266 Pin | Connection |
|-------------|-----------|
| D0 (GPIO16) | Servo signal wire |
| 5V (VCC) | Servo power |
| GND | Servo ground (shared with ESP) |

---

## 💻 Software Setup

### 1. Install Board Support

- In Arduino IDE → **Preferences** → add:
  ```
  https://arduino.esp8266.com/stable/package_esp8266com_index.json
  ```

- Go to **Tools** → **Board** → **Boards Manager**  
  Install **ESP8266 by ESP8266 Community**.

### 2. Select Board

Choose **NodeMCU 1.0 (ESP-12E Module)** or your ESP8266 variant.

### 3. Libraries Required

All are part of the ESP8266 Arduino core:
- `ESP8266WiFi.h`
- `ESP8266WebServer.h`
- `Servo.h`
- `time.h`

No extra installations needed.

### 4. Upload the Code

- Open the `.ino` file in Arduino IDE.
- Update your Wi-Fi credentials:
  ```cpp
  const char* ssid = "Namai";
  const char* password = "nam*1234";
  ```
- Select the correct port and board.
- Upload.

---

## 🌐 Usage

1. Open Serial Monitor at 115200 baud.

2. After connecting to Wi-Fi, you'll see an IP address:
   ```
   Access the web portal at: http://192.168.43.120
   ```

3. Open that URL on your phone or laptop (both must be on the same network).

4. The web interface shows:
   - Current synchronized time
   - Configured alarm time
   - Countdown until next trigger
   - Input to set a new time
   - Test Servo Now button

---

## 🕒 How It Works

### 1. Startup
- Connects to configured Wi-Fi.
- Syncs time from NTP server (pool.ntp.org).
- Waits until time sync is successful before any alarm action.

### 2. Daily Actuation
- At the specified hour and minute, the servo performs:
  ```
  0° → 140° → 0°
  ```
- Ensures actuation only once per day.

### 3. Manual Control
- The "Test Servo Now" button can trigger the servo anytime for diagnostics or calibration.

---

## 🧠 Future Improvements

- Replace servo with relay or solid-state switch for higher power lines.
- Add multiple dump switch channels using web-configurable profiles.
- Add EEPROM or SPIFFS storage to preserve alarm time after reset.
- Add toggle for skip/enable next day's alarm.
- Integrate OTA (Over-the-Air) firmware update feature.

---

## 📸 Interface Preview

The web interface uses a minimal dark theme for mobile usability.

```
---------------------------------------
| ESP8266 Smart Dump Switch Controller |
---------------------------------------
[Current Time]   09:14:23
[Alarm Time]     09:15
Next Trigger In: 0 hours 1 minute
---------------------------------------
[Set Alarm Time]  [ Save Alarm ]
[Test Servo Now]
---------------------------------------
```

---

## ⚠️ Safety & Power Notes

- The servo must be powered from a dedicated 5 V source; do not draw high current directly from the ESP8266's 5 V pin.
- Always common the ground between ESP8266 and the servo supply.
- Ensure physical dump switches can safely be toggled by a servo (mechanically free, not jammed).

---

## 🧾 License

This project is open for educational and personal non-commercial use.
Feel free to adapt the code for your own smart home setups or hardware automation systems.

---
