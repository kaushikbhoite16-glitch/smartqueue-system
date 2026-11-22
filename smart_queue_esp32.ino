/*
 * ======================================================================================
 * SmartQueue: IoT-Based Digital Queue Management System
 * Microcontroller: ESP32 DevKit V1
 * Course: Logic Design and Microprocessor (LDM)
 * 
 * Hardware Connections:
 * - 16x2 LCD SDA       -> BSS138 LV1 / HV1 -> ESP32 GPIO 21
 * - 16x2 LCD SCL       -> BSS138 LV2 / HV2 -> ESP32 GPIO 22
 * - Next Token Button  -> ESP32 GPIO 18 (with internal PULLUP, connected to GND on press)
 * - Repeat Alert Button-> ESP32 GPIO 19 (with internal PULLUP, connected to GND on press)
 * - Reset Button       -> ESP32 GPIO 25 (with internal PULLUP, connected to GND on press)
 * - Active Buzzer (+)  -> ESP32 GPIO 23 (Buzzer (-) to GND)
 * 
 * Required Arduino IDE Libraries:
 * 1. "LiquidCrystal I2C" by Frank de Brabander
 * 2. "Firebase ESP32 Client" (or "Firebase Arduino Client Library for ESP8266 and ESP32") by Mobizt
 * ======================================================================================
 */

#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Firebase_ESP_Client.h>

// Provide the RTDB payload printing info and other helper functions
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

// ---------------------- 1. WIFI & FIREBASE CONFIG ----------------------
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// Firebase API Key (From Firebase Project Settings -> Web API Key)
#define API_KEY "AIzaSyC-MoBNjUM6JdA8qHpf5u3KKKa3JRPZaZk"

// Firebase Realtime Database URL
#define DATABASE_URL "https://smartqueue-iot-default-rtdb.asia-southeast1.firebasedatabase.app"

// ---------------------- 2. PIN DEFINITIONS ----------------------
#define PIN_BTN_NEXT   18
#define PIN_BTN_REPEAT 19
#define PIN_BTN_RESET  25
#define PIN_BUZZER     23

// ---------------------- 3. PERIPHERALS SETUP ----------------------
// 16x2 LCD at I2C address 0x27 (or 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Firebase Data and Auth Objects
FirebaseData fbdoStream;
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// State Variables
int currentServingToken = 0;
int lastIssuedToken = 0;
unsigned long lastBuzzerTrigger = 0;

// Button Debounce Timers
unsigned long lastDebounceNext = 0;
unsigned long lastDebounceRepeat = 0;
unsigned long lastDebounceReset = 0;
const unsigned long DEBOUNCE_DELAY = 300; // 300ms debounce

// ---------------------- 4. HELPER FUNCTIONS ----------------------

// Sound the buzzer pattern for a called token
void soundBuzzerAlert() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(120);
    digitalWrite(PIN_BUZZER, LOW);
    delay(80);
  }
}

// Format token to 3-digit string (e.g., 001, 042)
String formatToken(int token) {
  if (token <= 0) return "---";
  char buf[8];
  sprintf(buf, "%03d", token);
  return String(buf);
}

// Update the 16x2 LCD Display
void updateLCDDisplay() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("  SMART QUEUE   ");
  lcd.setCursor(0, 1);
  if (currentServingToken > 0) {
    lcd.print("NOW SERVING: ");
    lcd.print(formatToken(currentServingToken));
  } else {
    lcd.print("  PLEASE WAIT   ");
  }
}

// Firebase Stream Callback for Realtime Database updates
void streamCallback(FirebaseStream data) {
  Serial.printf("\nStream Path: %s, Event: %s, Data: %s\n", 
                data.streamPath().c_str(), 
                data.eventType().c_str(), 
                data.stringData().c_str());

  // If the stream is listening to /queue
  if (data.dataType() == "json") {
    FirebaseJson *json = data.to<FirebaseJson *>();
    FirebaseJsonData jsonData;
    
    // Check if currentToken changed
    if (json->get(jsonData, "currentToken")) {
      int newServing = jsonData.to<int>();
      if (newServing != currentServingToken) {
        currentServingToken = newServing;
        updateLCDDisplay();
        if (currentServingToken > 0) {
          soundBuzzerAlert();
        }
      }
    }
    
    // Check lastToken
    if (json->get(jsonData, "lastToken")) {
      lastIssuedToken = jsonData.to<int>();
    }

    // Check buzzer trigger
    if (json->get(jsonData, "buzzerTrigger")) {
      unsigned long trig = jsonData.to<unsigned long>();
      if (trig != lastBuzzerTrigger && trig > 0) {
        lastBuzzerTrigger = trig;
        soundBuzzerAlert();
      }
    }
  } 
  else if (data.dataType() == "int") {
    // If stream is specifically on /queue/currentToken
    if (data.dataPath() == "/currentToken" || data.dataPath() == "/") {
      int newServing = data.intData();
      if (newServing != currentServingToken) {
        currentServingToken = newServing;
        updateLCDDisplay();
        if (currentServingToken > 0) {
          soundBuzzerAlert();
        }
      }
    }
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("Firebase stream timeout, resuming...");
  }
}

// ---------------------- 5. SETUP ----------------------
void setup() {
  Serial.begin(115200);

  // Initialize GPIOs
  pinMode(PIN_BTN_NEXT, INPUT_PULLUP);
  pinMode(PIN_BTN_REPEAT, INPUT_PULLUP);
  pinMode(PIN_BTN_RESET, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Initialize LCD
  Wire.begin(21, 22); // SDA = 21, SCL = 22
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("SmartQueue Init");
  lcd.setCursor(0, 1);
  lcd.print("Connecting WiFi");

  // Connect to WiFi
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 25) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected!");
    lcd.setCursor(0, 1);
    lcd.print("Syncing Cloud...");
  } else {
    Serial.println("\nWiFi Failed!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Conn Failed");
    delay(2000);
  }

  // Initialize Firebase
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Use anonymous sign-in or plain database access
  config.token_status_callback = tokenStatusCallback;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // Read initial queue state
  if (Firebase.RTDB.getInt(&fbdo, "/queue/currentToken")) {
    currentServingToken = fbdo.intData();
  }
  if (Firebase.RTDB.getInt(&fbdo, "/queue/lastToken")) {
    lastIssuedToken = fbdo.intData();
  }

  // Start Realtime Stream on "/queue"
  if (!Firebase.RTDB.beginStream(&fbdoStream, "/queue")) {
    Serial.printf("Stream begin error: %s\n", fbdoStream.errorReason().c_str());
  } else {
    Firebase.RTDB.setStreamCallback(&fbdoStream, streamCallback, streamTimeoutCallback);
  }

  updateLCDDisplay();
}

// ---------------------- 6. MAIN LOOP ----------------------
void loop() {
  unsigned long now = millis();

  // Read physical hardware buttons (Active LOW)
  bool btnNextPressed   = (digitalRead(PIN_BTN_NEXT) == LOW);
  bool btnRepeatPressed = (digitalRead(PIN_BTN_REPEAT) == LOW);
  bool btnResetPressed  = (digitalRead(PIN_BTN_RESET) == LOW);

  // Button 1: Call Next Token
  if (btnNextPressed && (now - lastDebounceNext > DEBOUNCE_DELAY)) {
    lastDebounceNext = now;
    Serial.println("Hardware Button Pressed: Call Next");

    // Fetch latest lastToken to ensure we don't exceed queue
    if (Firebase.RTDB.getInt(&fbdo, "/queue/lastToken")) {
      lastIssuedToken = fbdo.intData();
    }

    if (currentServingToken < lastIssuedToken) {
      int nextToken = currentServingToken + 1;
      
      FirebaseJson updateJson;
      updateJson.set("queue/currentToken", nextToken);
      updateJson.set("queue/buzzerTrigger", (int)now);
      
      String tokenPath = "tokens/" + String(nextToken) + "/status";
      updateJson.set(tokenPath.c_str(), "serving");

      if (currentServingToken > 0) {
        String prevPath = "tokens/" + String(currentServingToken) + "/status";
        updateJson.set(prevPath.c_str(), "completed");
      }

      Firebase.RTDB.updateNode(&fbdo, "/", &updateJson);
    } else {
      Serial.println("No more tokens in queue.");
      // Short error beep
      digitalWrite(PIN_BUZZER, HIGH);
      delay(300);
      digitalWrite(PIN_BUZZER, LOW);
    }
  }

  // Button 2: Repeat Alert (Recall)
  if (btnRepeatPressed && (now - lastDebounceRepeat > DEBOUNCE_DELAY)) {
    lastDebounceRepeat = now;
    Serial.println("Hardware Button Pressed: Repeat Buzzer");
    soundBuzzerAlert();
    // Also notify cloud
    Firebase.RTDB.setInt(&fbdo, "/queue/buzzerTrigger", (int)now);
  }

  // Button 3: Reset Queue
  if (btnResetPressed && (now - lastDebounceReset > DEBOUNCE_DELAY)) {
    lastDebounceReset = now;
    Serial.println("Hardware Button Pressed: Reset Queue");

    FirebaseJson resetJson;
    resetJson.set("queue/currentToken", 0);
    resetJson.set("queue/lastToken", 0);
    resetJson.set("queue/buzzerTrigger", 0);

    Firebase.RTDB.updateNode(&fbdo, "/", &resetJson);
    Firebase.RTDB.deleteNode(&fbdo, "/tokens");

    currentServingToken = 0;
    lastIssuedToken = 0;
    updateLCDDisplay();
    
    digitalWrite(PIN_BUZZER, HIGH);
    delay(500);
    digitalWrite(PIN_BUZZER, LOW);
  }

  delay(20); // Small loop delay for CPU yield
}
