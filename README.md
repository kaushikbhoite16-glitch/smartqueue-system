# SmartQueue – IoT-Based Digital Queue Management System

A complete real-time IoT queue management system connecting an **ESP32 microcontroller**, a **Firebase Realtime Database**, and a **Web Dashboard** (Patient & Receptionist).

---

## 📁 Project Structure

```
f:\ldm\
│
├── esp32_firmware\
│   └── smart_queue_esp32.ino      # ESP32 C++ firmware with Firebase streaming, LCD & buzzer control
│
├── website\
│   ├── index.html                 # Portal launchpad (Patient vs Admin selection)
│   ├── patient.html               # Patient token generation & live queue tracker
│   ├── admin.html                 # Receptionist / Admin queue management console
│   ├── style.css                  # Modern responsive styling
│   └── firebase-config.js         # Firebase API key & Database URL configuration
│
└── README.md                      # Complete setup & demonstration instructions
```

---

## 🚀 Step 1: Set Up Firebase in 3 Minutes

1. Go to the [Firebase Console](https://console.firebase.google.com/) and click **Add project**.
2. Name it (e.g. `smartqueue-iot`), disable Google Analytics for simplicity, and click **Create Project**.
3. In the left sidebar, navigate to **Build** → **Realtime Database** → click **Create Database**.
   - Select any server location (e.g., United States or Singapore).
   - Choose **Start in test mode** (allows read/write during development and viva demo).
   - Click **Enable**.
4. Copy your Realtime Database URL:
   `https://<your-project-id>-default-rtdb.firebaseio.com/`
5. Go to the **Rules** tab of Realtime Database and verify it is:
   ```json
   {
     "rules": {
       ".read": true,
       ".write": true
     }
   }
   ```
6. Get your Web API Key:
   - Click the **Gear icon ⚙️** (next to Project Overview) → **Project settings**.
   - Under the **General** tab, scroll down to **Your apps** and click the Web icon `</>`.
   - Register the app as `SmartQueue Web`.
   - Copy the `firebaseConfig` values (`apiKey`, `databaseURL`, `projectId`, etc.).

---

## 🌐 Step 2: Configure the Website

1. Open `f:\ldm\website\firebase-config.js` in any text editor.
2. Paste your project values:
   ```javascript
   const firebaseConfig = {
     apiKey: "AIzaSy...",
     authDomain: "smartqueue-iot.firebaseapp.com",
     databaseURL: "https://smartqueue-iot-default-rtdb.firebaseio.com",
     projectId: "smartqueue-iot",
     storageBucket: "smartqueue-iot.appspot.com",
     messagingSenderId: "123456789",
     appId: "1:123456789:web:abcdef"
   };
   ```
3. Open `f:\ldm\website\index.html` directly in your browser (Google Chrome, Edge, Firefox).
   - Open `patient.html` to generate a token.
   - Open `admin.html` to view the waiting queue.

---

## ⚡ Step 3: Flash the ESP32

1. Open `f:\ldm\esp32_firmware\smart_queue_esp32.ino` in Arduino IDE.
2. Install the required libraries via **Sketch** → **Include Library** → **Manage Libraries...**:
   - `LiquidCrystal I2C` (by Frank de Brabander)
   - `Firebase Arduino Client Library for ESP8266 and ESP32` (by Mobizt)
3. In `smart_queue_esp32.ino`, fill in your Wi-Fi and Firebase credentials:
   ```cpp
   #define WIFI_SSID "Your_WiFi_Name"
   #define WIFI_PASSWORD "Your_WiFi_Password"

   #define API_KEY "Your_Firebase_Web_API_Key"
   #define DATABASE_URL "https://your-project-default-rtdb.firebaseio.com/"
   ```
4. Select Board: **DOIT ESP32 DEVKIT V1** (or ESP32 Dev Module).
5. Connect ESP32 via USB and click **Upload**.

---

## 🔌 Hardware Pinout Reference

| Component Pin           | Logic Level Converter | ESP32 GPIO | Notes |
| :---------------------- | :-------------------- | :--------- | :---- |
| 16×2 LCD SDA            | HV1 ↔ LV1             | GPIO 21    | Bidirectional I²C |
| 16×2 LCD SCL            | HV2 ↔ LV2             | GPIO 22    | Bidirectional I²C |
| Next Token Push Button  | Direct to ESP32       | GPIO 18    | Internal Pullup (pressed = LOW) |
| Repeat Alert Button     | Direct to ESP32       | GPIO 19    | Internal Pullup (pressed = LOW) |
| Reset Button            | Direct to ESP32       | GPIO 25    | Internal Pullup (pressed = LOW) |
| Active Buzzer (+)       | Direct / Transistor   | GPIO 23    | Active HIGH output |
| All Ground Pins         | Shared Rail           | GND        | Common ground |

---

## 🎯 Final Demonstration Workflow

1. **Power up ESP32**:
   - LCD shows `Connecting WiFi` → `WiFi Connected!` → `SMART QUEUE / PLEASE WAIT`.
2. **Patient takes token**:
   - Patient visits `patient.html` and clicks **Generate New Token**.
   - Patient receives **#001**.
3. **Admin calls token**:
   - Receptionist opens `admin.html` and clicks **Call Next Token** (or receptionist presses hardware Button 1 on GPIO 18).
   - Firebase Realtime Database updates `/queue/currentToken = 1`.
4. **Hardware responds in real-time**:
   - ESP32 stream callback fires within 100 milliseconds.
   - LCD updates to: `NOW SERVING: 001`.
   - Buzzer sounds 3 crisp alert beeps.
5. **Patient screen updates**:
   - Patient's browser flashes green: `🔔 IT'S YOUR TURN! PROCEED TO COUNTER` and rings a chime sound.
6. **Repeat alert**:
   - Pressing Button 2 on ESP32 or clicking **Ring Buzzer Again** on the dashboard beeps the buzzer without changing the queue number.
7. **Reset session**:
   - Clicking **Reset Queue** or pressing Button 3 clears all tokens and resets counter to 0.
