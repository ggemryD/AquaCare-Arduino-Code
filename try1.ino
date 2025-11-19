
// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <WebServer.h>
// #include <Preferences.h>

// // Firebase Add-ons
// #include "addons/TokenHelper.h"
// #include "addons/RTDBHelper.h"

// // Firebase credentials
// #define DATABASE_URL "https://aquacare-838df-default-rtdb.firebaseio.com"
// #define DATABASE_SECRET "BPjYiKNgAeY1M6D2OjYeozqWoWlSjF12ONBN2H6g"

// // Ultrasonic sensor pins
// #define TRIG_PIN 25
// #define ECHO_PIN 27

// const float emptyDistance = 20.93; // cm
// const float fullDistance = 6.35;   // cm

// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// Preferences preferences;
// WebServer server(80);

// bool firebaseReady = false;
// bool lowWaterNotified = false;
// bool fullWaterNotified = false;
// String userUID = "";
// bool configurationMode = false;

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   pinMode(TRIG_PIN, OUTPUT);
//   pinMode(ECHO_PIN, INPUT);

//   // Check if we have all required credentials
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   userUID = preferences.getString("uid", "");
//   preferences.end();

//   // Always start AP mode (config portal always available)
//   startAPMode();

//   if (ssid == "" || password == "" || userUID == "") {
//     Serial.println("❌ Missing credentials. Waiting for setup...");
//     configurationMode = true;
//     return;
//   }

//   // Connect to WiFi in STA mode
//   connectToWiFi();
//   initializeFirebase();

//   Serial.println("✅ Setup complete!");
// }

// void loop() {
//   // Always keep config portal alive
//   server.handleClient();

//   if (configurationMode) {
//     return; // stay in config portal only until credentials are saved
//   }

//   // Normal operation
//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("❌ WiFi disconnected! Reconnecting...");
//     connectToWiFi();
//     return;
//   }

//   if (!Firebase.ready()) {
//     Serial.println("❌ Firebase not ready, waiting...");
//     delay(2000);
//     return;
//   }

//   float avgDistance = measureAverageDistance();
//   if (avgDistance < 0) {
//     Serial.println("⚠️ Sensor reading failed, skipping...");
//     delay(5000);
//     return;
//   }

//   float waterPercent = calculateWaterLevel(avgDistance);
//   float liquidHeight = (waterPercent / 100.0) * (emptyDistance - fullDistance);

//   Serial.printf("Distance: %.2f cm, Water: %.2f%%, Height: %.2f cm\n",
//                 avgDistance, waterPercent, liquidHeight);

//   String base = "/users/" + userUID + "/waterLevel";
//   bool uploadSuccess = true;

//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/percent", waterPercent)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/distance", avgDistance)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/height", liquidHeight)) uploadSuccess = false;
//   if (!Firebase.RTDB.setTimestamp(&fbdo, base + "/lastUpdate")) uploadSuccess = false;

//   // Alerts
//   String alertPath = "/users/" + userUID + "/alerts/status";
//   String alertStatus = "NORMAL";

//   if (waterPercent < 20.0 && waterPercent > 0.0) {
//     if (!lowWaterNotified) {
//       alertStatus = "LOW_WATER";
//       lowWaterNotified = true;
//       fullWaterNotified = false;
//       Serial.println("🚨 LOW WATER ALERT!");
//     } else {
//       alertStatus = "LOW_WATER";
//     }
//   } else if (waterPercent >= 98.6) {
//     if (!fullWaterNotified) {
//       alertStatus = "TANK_FULL";
//       fullWaterNotified = true;
//       lowWaterNotified = false;
//       Serial.println("🚨 TANK FULL ALERT!");
//     } else {
//       alertStatus = "TANK_FULL";
//     }
//   } else {
//     if (waterPercent >= 20.0 && waterPercent < 98.6) {
//       lowWaterNotified = false;
//       fullWaterNotified = false;
//       alertStatus = "NORMAL";
//     }
//   }

//   if (!Firebase.RTDB.setString(&fbdo, alertPath, alertStatus)) uploadSuccess = false;

//   if (uploadSuccess) {
//     Serial.println("✅ Data uploaded to Firebase");
//   } else {
//     Serial.println("⚠️ Upload failed");
//   }

//   delay(5000);
// }

// void initializeFirebase() {
//   config.database_url = DATABASE_URL;
//   config.signer.tokens.legacy_token = DATABASE_SECRET;
//   fbdo.setBSSLBufferSize(4096, 1024);
//   fbdo.setResponseSize(2048);

//   Serial.println("🔥 Initializing Firebase...");
//   Firebase.begin(&config, &auth);
//   Firebase.reconnectWiFi(true);

//   unsigned long startTime = millis();
//   while (!Firebase.ready() && (millis() - startTime) < 30000) {
//     Serial.print(".");
//     delay(1000);
//   }

//   if (Firebase.ready()) {
//     Serial.println("\n✅ Firebase is ready!");
//     firebaseReady = true;
//   } else {
//     Serial.println("\n❌ Firebase failed to init");
//   }
// }

// // ==== Wi-Fi Setup ====

// // Always start AP mode
// void startAPMode() {
//   WiFi.mode(WIFI_AP_STA);               // Dual mode
//   WiFi.softAP("AquaCare-Setup");        // Always visible
//   Serial.println("📡 SoftAP started: AquaCare-Setup");
//   Serial.println("🌐 Config portal: http://192.168.4.1");

//   // Web server
//   server.on("/", HTTP_GET, []() {
//     String html = "<html><body><h2>AquaCare Setup</h2>";
//     html += "<form method='POST' action='/connect'>";
//     html += "WiFi SSID: <input name='ssid'><br>";
//     html += "WiFi Password: <input name='password' type='password'><br>";
//     html += "Firebase UID: <input name='uid'><br>";
//     html += "<input type='submit' value='Save & Connect'>";
//     html += "</form></body></html>";
//     server.send(200, "text/html", html);
//   });

//   server.on("/connect", HTTP_POST, []() {
//     String ssid = server.arg("ssid");
//     String password = server.arg("password");
//     String uid = server.arg("uid");

//     if (ssid != "" && password != "" && uid != "") {
//       preferences.begin("wifi", false);
//       preferences.putString("ssid", ssid);
//       preferences.putString("password", password);
//       preferences.putString("uid", uid);
//       preferences.end();

//       server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
//       delay(2000);
//       ESP.restart();
//     } else {
//       server.send(400, "text/html", "<h3>❌ Error: All fields required!</h3>");
//     }
//   });

//   server.begin();
// }

// void connectToWiFi() {
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   preferences.end();

//   WiFi.begin(ssid.c_str(), password.c_str());
//   Serial.println("📶 Connecting to Wi-Fi: " + ssid);

//   int retries = 0;
//   while (WiFi.status() != WL_CONNECTED && retries < 15) {
//     Serial.print(".");
//     delay(1000);
//     retries++;
//   }

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\n✅ Wi-Fi connected!");
//     Serial.println("📡 IP: " + WiFi.localIP().toString());
//   } else {
//     Serial.println("\n❌ Wi-Fi connect failed. Sticking with AP only");
//   }
// }

// // ==== Ultrasonic Sensor ====
// float measureAverageDistance() {
//   int readings = 5;
//   float total = 0;
//   int valid = 0;

//   for (int i = 0; i < readings; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);
//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);
//     if (duration > 0) {
//       float distance = duration * 0.034 / 2.0;
//       if (distance > 2.0 && distance < 400.0) {
//         total += distance;
//         valid++;
//       }
//     }
//     delay(50);
//   }
//   return valid > 0 ? total / valid : -1;
// }

// float calculateWaterLevel(float avgDistance) {
//   if (avgDistance < 0) return -1;

//   if (avgDistance >= emptyDistance - 0.5) return 0.0;
//   if (avgDistance <= fullDistance + 0.5) return 100.0;

//   float waterPercent = ((emptyDistance - avgDistance) / (emptyDistance - fullDistance)) * 100.0;
//   return constrain(waterPercent, 0.0, 100.0);
// }

// kaning babaw kay ok nani ang aquacare setup na network, always makita ------------------------------------


// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <WebServer.h>
// #include <Preferences.h>
// #include <OneWire.h>
// #include <DallasTemperature.h>

// // Firebase Add-ons
// #include "addons/TokenHelper.h"
// #include "addons/RTDBHelper.h"

// // Firebase credentials
// #define DATABASE_URL "https://aquacare-838df-default-rtdb.firebaseio.com"
// #define DATABASE_SECRET "BPjYiKNgAeY1M6D2OjYeozqWoWlSjF12ONBN2H6g"

// // Ultrasonic sensor pins
// #define TRIG_PIN 25
// #define ECHO_PIN 27
// const float emptyDistance = 20.93; // cm
// const float fullDistance = 6.35;   // cm

// // DS18B20 (Temperature)
// #define ONE_WIRE_BUS 4
// OneWire oneWire(ONE_WIRE_BUS);
// DallasTemperature tempSensor(&oneWire);

// // pH Sensor
// #define PH_PIN 35
// float phValue = 0;

// // TDS Sensor
// #define TDS_PIN 34
// #define VREF 3.3
// #define SCOUNT 30
// int analogBuffer[SCOUNT];
// int analogBufferIndex = 0;
// float tdsValue = 0;

// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// Preferences preferences;
// WebServer server(80);

// bool firebaseReady = false;
// bool lowWaterNotified = false;
// bool fullWaterNotified = false;
// String userUID = "";
// bool configurationMode = false;

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   pinMode(TRIG_PIN, OUTPUT);
//   pinMode(ECHO_PIN, INPUT);

//   // Start DS18B20
//   tempSensor.begin();

//   // Check WiFi creds
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   userUID = preferences.getString("uid", "");
//   preferences.end();

//   startAPMode();

//   if (ssid == "" || password == "" || userUID == "") {
//     Serial.println("❌ Missing credentials. Waiting for setup...");
//     configurationMode = true;
//     return;
//   }

//   connectToWiFi();
//   initializeFirebase();

//   Serial.println("✅ Setup complete!");
// }

// void loop() {
//   server.handleClient();

//   if (configurationMode) return;

//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("❌ WiFi disconnected! Reconnecting...");
//     connectToWiFi();
//     return;
//   }

//   if (!Firebase.ready()) {
//     Serial.println("❌ Firebase not ready, waiting...");
//     delay(2000);
//     return;
//   }

//   // ===== Ultrasonic Water Level =====
//   float avgDistance = measureAverageDistance();
//   float waterPercent = calculateWaterLevel(avgDistance);
//   float liquidHeight = (waterPercent / 100.0) * (emptyDistance - fullDistance);

//   // ===== Temperature (DS18B20) =====
//   tempSensor.requestTemperatures();
//   float temperatureC = tempSensor.getTempCByIndex(0);

//   // ===== pH Sensor =====
//   // int rawPH = analogRead(PH_PIN);
//   // float voltagePH = rawPH * (3.3 / 4095.0);
//   // phValue = 7 + ((2.5 - voltagePH) / 0.18); // Needs calibration

//   // ===== pH Sensor =====
//   int rawPH = analogRead(PH_PIN);
//   float voltagePH = rawPH * (3.3 / 4095.0);

//   // Calibration constants (example values, replace with your measurements!)
//   float slope = -6.0;     // adjust after testing
//   float intercept = 22.0; // adjust after testing

//   phValue = slope * voltagePH + intercept;

//   Serial.printf("pH Sensor: raw=%d, voltage=%.3f V, pH=%.2f\n",
//                 rawPH, voltagePH, phValue);


//   // ===== TDS Sensor =====
//   int rawTDS = analogRead(TDS_PIN);
//   float voltageTDS = rawTDS * (3.3 / 4095.0);
//   tdsValue = (133.42 * voltageTDS * voltageTDS * voltageTDS
//              - 255.86 * voltageTDS * voltageTDS
//              + 857.39 * voltageTDS) * 0.5; // Needs calibration

//   // ===== Print Values =====
//   Serial.printf("Distance: %.2f cm | Water: %.2f%% | Height: %.2f cm\n",
//                 avgDistance, waterPercent, liquidHeight);
//   Serial.printf("🌡 Temp: %.2f °C | pH: %.2f | TDS: %.2f ppm\n",
//                 temperatureC, phValue, tdsValue);

//   // ===== Upload to Firebase =====
//   String base = "/users/" + userUID;

//   bool uploadSuccess = true;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/percent", waterPercent)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/distance", avgDistance)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/height", liquidHeight)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", temperatureC)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/sensors/pH", phValue)) uploadSuccess = false;
//   if (!Firebase.RTDB.setFloat(&fbdo, base + "/sensors/tds", tdsValue)) uploadSuccess = false;
//   if (!Firebase.RTDB.setTimestamp(&fbdo, base + "/lastUpdate")) uploadSuccess = false;

//   // Alerts
//   String alertPath = base + "/alerts/status";
//   String alertStatus = "NORMAL";
//   if (waterPercent < 20.0 && waterPercent > 0.0) {
//     alertStatus = "LOW_WATER";
//     Serial.println("🚨 LOW WATER ALERT!");
//   } else if (waterPercent >= 98.6) {
//     alertStatus = "TANK_FULL";
//     Serial.println("🚨 TANK FULL ALERT!");
//   }
//   Firebase.RTDB.setString(&fbdo, alertPath, alertStatus);

//   if (uploadSuccess) Serial.println("✅ Data uploaded to Firebase");
//   else Serial.println("⚠️ Upload failed");

//   delay(5000);
// }

// // ===== Firebase =====
// void initializeFirebase() {
//   config.database_url = DATABASE_URL;
//   config.signer.tokens.legacy_token = DATABASE_SECRET;
//   fbdo.setBSSLBufferSize(4096, 1024);
//   fbdo.setResponseSize(2048);

//   Serial.println("🔥 Initializing Firebase...");
//   Firebase.begin(&config, &auth);
//   Firebase.reconnectWiFi(true);

//   unsigned long startTime = millis();
//   while (!Firebase.ready() && (millis() - startTime) < 30000) {
//     Serial.print(".");
//     delay(1000);
//   }

//   if (Firebase.ready()) {
//     Serial.println("\n✅ Firebase is ready!");
//     firebaseReady = true;
//   } else {
//     Serial.println("\n❌ Firebase failed to init");
//   }
// }

// // ===== WiFi =====
// void startAPMode() {
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP("AquaCare-Setup");
//   Serial.println("📡 SoftAP started: AquaCare-Setup");
//   Serial.println("🌐 Config portal: http://192.168.4.1");

//   server.on("/", HTTP_GET, []() {
//     String html = "<html><body><h2>AquaCare Setup</h2>";
//     html += "<form method='POST' action='/connect'>";
//     html += "WiFi SSID: <input name='ssid'><br>";
//     html += "WiFi Password: <input name='password' type='password'><br>";
//     html += "Firebase UID: <input name='uid'><br>";
//     html += "<input type='submit' value='Save & Connect'>";
//     html += "</form></body></html>";
//     server.send(200, "text/html", html);
//   });

//   server.on("/connect", HTTP_POST, []() {
//     String ssid = server.arg("ssid");
//     String password = server.arg("password");
//     String uid = server.arg("uid");

//     if (ssid != "" && password != "" && uid != "") {
//       preferences.begin("wifi", false);
//       preferences.putString("ssid", ssid);
//       preferences.putString("password", password);
//       preferences.putString("uid", uid);
//       preferences.end();

//       server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
//       delay(2000);
//       ESP.restart();
//     } else {
//       server.send(400, "text/html", "<h3>❌ Error: All fields required!</h3>");
//     }
//   });

//   server.begin();
// }

// void connectToWiFi() {
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   preferences.end();

//   WiFi.begin(ssid.c_str(), password.c_str());
//   Serial.println("📶 Connecting to Wi-Fi: " + ssid);

//   int retries = 0;
//   while (WiFi.status() != WL_CONNECTED && retries < 15) {
//     Serial.print(".");
//     delay(1000);
//     retries++;
//   }

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\n✅ Wi-Fi connected!");
//     Serial.println("📡 IP: " + WiFi.localIP().toString());
//   } else {
//     Serial.println("\n❌ Wi-Fi connect failed. Sticking with AP only");
//   }
// }

// // ===== Ultrasonic =====
// float measureAverageDistance() {
//   int readings = 5;
//   float total = 0;
//   int valid = 0;

//   for (int i = 0; i < readings; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);
//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);
//     if (duration > 0) {
//       float distance = duration * 0.034 / 2.0;
//       if (distance > 2.0 && distance < 400.0) {
//         total += distance;
//         valid++;
//       }
//     }
//     delay(50);
//   }
//   return valid > 0 ? total / valid : -1;
// }

// float calculateWaterLevel(float avgDistance) {
//   if (avgDistance < 0) return -1;
//   if (avgDistance >= emptyDistance - 0.5) return 0.0;
//   if (avgDistance <= fullDistance + 0.5) return 100.0;
//   float waterPercent = ((emptyDistance - avgDistance) / (emptyDistance - fullDistance)) * 100.0;
//   return constrain(waterPercent, 0.0, 100.0);
// }


// ---------------------------------------------------

// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <WebServer.h>
// #include <Preferences.h>
// #include <OneWire.h>
// #include <DallasTemperature.h>

// // Firebase Add-ons
// #include "addons/TokenHelper.h"
// #include "addons/RTDBHelper.h"

// // Firebase credentials
// #define DATABASE_URL "https://aquacare-838df-default-rtdb.firebaseio.com"
// #define DATABASE_SECRET "BPjYiKNgAeY1M6D2OjYeozqWoWlSjF12ONBN2H6g"

// // Ultrasonic sensor pins
// #define TRIG_PIN 25
// #define ECHO_PIN 27
// const float emptyDistance = 20.93; // cm
// const float fullDistance = 6.35;   // cm

// // DS18B20 (Temperature)
// #define ONE_WIRE_BUS 4
// OneWire oneWire(ONE_WIRE_BUS);
// DallasTemperature tempSensor(&oneWire);

// // pH Sensor
// #define PH_PIN 35
// float phValue = 0;

// // TDS Sensor
// #define TDS_PIN 34
// #define VREF 3.3
// #define SCOUNT 30
// int analogBuffer[SCOUNT];
// int analogBufferIndex = 0;
// float tdsValue = 0;

// // Pump
// #define PUMP_PIN 14  // change to your actual GPIO


// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// Preferences preferences;
// WebServer server(80);

// bool firebaseReady = false;
// bool lowWaterNotified = false;
// bool fullWaterNotified = false;
// String userUID = "";
// bool configurationMode = false;

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   pinMode(TRIG_PIN, OUTPUT);
//   pinMode(ECHO_PIN, INPUT);
  
//   pinMode(PUMP_PIN, OUTPUT);
//   digitalWrite(PUMP_PIN, LOW); // default off


//   // Start DS18B20
//   tempSensor.begin();

//   // Check WiFi creds
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   userUID = preferences.getString("uid", "");
//   preferences.end();

//   startAPMode();

//   if (ssid == "" || password == "" || userUID == "") {
//     Serial.println("❌ Missing credentials. Waiting for setup...");
//     configurationMode = true;
//     return;
//   }

//   connectToWiFi();
//   initializeFirebase();

//   Serial.println("✅ Setup complete!");
// }

// void loop() {
//   server.handleClient();

//   if (configurationMode) return;

//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("❌ WiFi disconnected! Reconnecting...");
//     connectToWiFi();
//     return;
//   }

//   if (!Firebase.ready()) {
//     Serial.println("❌ Firebase not ready, waiting...");
//     delay(2000);
//     return;
//   }

//   // ===== Base path =====
//   String base = "/users/" + userUID;
//   String pumpPath = base + "/pumpStatus";
//   String alertPath = base + "/alerts/status";

//   // ===== Ultrasonic Water Level =====
//   float avgDistance = measureAverageDistance();
//   float waterPercent = calculateWaterLevel(avgDistance);
//   float liquidHeight = (waterPercent / 100.0) * (emptyDistance - fullDistance);

//   // ===== Temperature (DS18B20) =====
//   tempSensor.requestTemperatures();
//   float temperatureC = tempSensor.getTempCByIndex(0);

//   // ===== pH Sensor (Calibrated) =====
//   float totalVoltage = 0;
//   int validReadings = 0;
//   const int phReadings = 10;

//   for (int i = 0; i < phReadings; i++) {
//     int rawPH = analogRead(PH_PIN);
//     if (rawPH > 0 && rawPH < 4095) {
//       totalVoltage += rawPH * (3.3 / 4095.0);
//       validReadings++;
//     }
//     delay(50);
//   }

//   if (validReadings > 0) {
//     float avgVoltage = totalVoltage / validReadings;
//     phValue = constrain(-5.70 * avgVoltage + (21.34 - 0.7), 0.0, 14.0);
//     Serial.printf("pH Debug: avgVoltage=%.3f V, pH=%.2f\n", avgVoltage, phValue);
//   } else {
//     phValue = 7.0;
//     Serial.println("❌ pH sensor read failed!");
//   }

//   // ===== TDS Sensor =====
//   int rawTDS = analogRead(TDS_PIN);
//   float voltageTDS = rawTDS * (3.3 / 4095.0);
//   tdsValue = (133.42 * voltageTDS * voltageTDS * voltageTDS
//              - 255.86 * voltageTDS * voltageTDS
//              + 857.39 * voltageTDS) * 0.5;

//   // ===== Print Values =====
//   Serial.printf("Distance: %.2f cm | Water: %.2f%% | Height: %.2f cm\n",
//                 avgDistance, waterPercent, liquidHeight);
//   Serial.printf("🌡 Temp: %.2f °C | pH: %.2f | TDS: %.2f ppm\n",
//                 temperatureC, phValue, tdsValue);

//   // ===== Pump Control =====
//   String pumpStatus;
//   if (Firebase.RTDB.getString(&fbdo, pumpPath)) {
//       pumpStatus = fbdo.stringData();
//       digitalWrite(PUMP_PIN, pumpStatus == "ON" ? HIGH : LOW);
//       Serial.println(pumpStatus == "ON" ? "💧 Pump ON" : "💧 Pump OFF");
//   } else {
//       Serial.println("⚠️ Pump status read failed");
//   }

//   // ===== Alerts =====
//   String alertStatus = "NORMAL";
//   if (waterPercent < 20.0 && waterPercent > 0.0) alertStatus = "LOW_WATER";
//   else if (waterPercent >= 98.6) alertStatus = "TANK_FULL";

//   Firebase.RTDB.setString(&fbdo, alertPath, alertStatus);
//   if (alertStatus != "NORMAL") Serial.println("🚨 " + alertStatus + " ALERT!");

//   // ===== Upload to Firebase =====
//   bool uploadSuccess = true;
//   uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/percent", waterPercent);
//   uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/distance", avgDistance);
//   uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/height", liquidHeight);
//   uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", temperatureC);
//   uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/pH", phValue);
//   uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/tds", tdsValue);
//   uploadSuccess &= Firebase.RTDB.setTimestamp(&fbdo, base + "/lastUpdate");

//   if (uploadSuccess) Serial.println("✅ Data uploaded to Firebase");
//   else Serial.println("⚠️ Upload failed");

//   delay(5000);
// }

// // ===== Firebase =====
// void initializeFirebase() {
//   config.database_url = DATABASE_URL;
//   config.signer.tokens.legacy_token = DATABASE_SECRET;
//   fbdo.setBSSLBufferSize(4096, 1024);
//   fbdo.setResponseSize(2048);

//   Serial.println("🔥 Initializing Firebase...");
//   Firebase.begin(&config, &auth);
//   Firebase.reconnectWiFi(true);

//   unsigned long startTime = millis();
//   while (!Firebase.ready() && (millis() - startTime) < 30000) {
//     Serial.print(".");
//     delay(1000);
//   }

//   if (Firebase.ready()) {
//     Serial.println("\n✅ Firebase is ready!");
//     firebaseReady = true;
//   } else {
//     Serial.println("\n❌ Firebase failed to init");
//   }
// }

// // ===== WiFi =====
// void startAPMode() {
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP("AquaCare-Setup");
//   Serial.println("📡 SoftAP started: AquaCare-Setup");
//   Serial.println("🌐 Config portal: http://192.168.4.1");

//   server.on("/", HTTP_GET, []() {
//     String html = "<html><body><h2>AquaCare Setup</h2>";
//     html += "<form method='POST' action='/connect'>";
//     html += "WiFi SSID: <input name='ssid'><br>";
//     html += "WiFi Password: <input name='password' type='password'><br>";
//     html += "Firebase UID: <input name='uid'><br>";
//     html += "<input type='submit' value='Save & Connect'>";
//     html += "</form></body></html>";
//     server.send(200, "text/html", html);
//   });

//   server.on("/connect", HTTP_POST, []() {
//     String ssid = server.arg("ssid");
//     String password = server.arg("password");
//     String uid = server.arg("uid");

//     if (ssid != "" && password != "" && uid != "") {
//       preferences.begin("wifi", false);
//       preferences.putString("ssid", ssid);
//       preferences.putString("password", password);
//       preferences.putString("uid", uid);
//       preferences.end();

//       server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
//       delay(2000);
//       ESP.restart();
//     } else {
//       server.send(400, "text/html", "<h3>❌ Error: All fields required!</h3>");
//     }
//   });

//   server.begin();
// }

// void connectToWiFi() {
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   preferences.end();

//   WiFi.begin(ssid.c_str(), password.c_str());
//   Serial.println("📶 Connecting to Wi-Fi: " + ssid);

//   int retries = 0;
//   while (WiFi.status() != WL_CONNECTED && retries < 15) {
//     Serial.print(".");
//     delay(1000);
//     retries++;
//   }

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\n✅ Wi-Fi connected!");
//     Serial.println("📡 IP: " + WiFi.localIP().toString());
//   } else {
//     Serial.println("\n❌ Wi-Fi connect failed. Sticking with AP only");
//   }
// }

// // ===== Ultrasonic =====
// float measureAverageDistance() {
//   int readings = 5;
//   float total = 0;
//   int valid = 0;

//   for (int i = 0; i < readings; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);
//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);
//     if (duration > 0) {
//       float distance = duration * 0.034 / 2.0;
//       if (distance > 2.0 && distance < 400.0) {
//         total += distance;
//         valid++;
//       }
//     }
//     delay(50);
//   }
//   return valid > 0 ? total / valid : -1;
// }

// float calculateWaterLevel(float avgDistance) {
//   if (avgDistance < 0) return -1;
//   if (avgDistance >= emptyDistance - 0.5) return 0.0;
//   if (avgDistance <= fullDistance + 0.5) return 100.0;
//   float waterPercent = ((emptyDistance - avgDistance) / (emptyDistance - fullDistance)) * 100.0;
//   return constrain(waterPercent, 0.0, 100.0);
// }

// ang babaw mao among legit na code========================================================================================


// int phPin = 35;       // use your actual analog pin (example: GPIO35 for ESP32)
// int adcValue = 0;     
// float voltage = 0.0;  
// float pH = 0.0;

// void setup() {
//   Serial.begin(115200);  // ESP32 works well at higher baud rates
// }

// void loop() {
//   adcValue = analogRead(phPin);              // read raw ADC value
//   voltage = adcValue * (3.3 / 4095.0);       // convert to voltage (3.3V ref, 12-bit ADC)

//   // Example calibration formula (adjust slope & intercept to your sensor’s datasheet or calibration)
//   float slope = -5.70;   // change based on your calibration
//   float intercept = 21.34 - 0.7; // change based on calibration
//   pH = slope * voltage + intercept;

//   Serial.print("ADC: "); 
//   Serial.print(adcValue);
//   Serial.print(" | Voltage: ");
//   Serial.print(voltage, 3);
//   Serial.print(" V | pH: ");
//   Serial.println(pH, 2);

//   delay(1000);
// }

// ang babaw ani mao amo gigamit for calibration sa ph sensor ====================================================

// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <WebServer.h>
// #include <Preferences.h>
// #include <OneWire.h>
// #include <DallasTemperature.h>

// // Firebase Add-ons
// #include "addons/TokenHelper.h"
// #include "addons/RTDBHelper.h"

// // Firebase credentials
// #define DATABASE_URL "https://aquacare-838df-default-rtdb.firebaseio.com"
// #define DATABASE_SECRET "BPjYiKNgAeY1M6D2OjYeozqWoWlSjF12ONBN2H6g"

// // Ultrasonic sensor pins
// #define TRIG_PIN 32
// #define ECHO_PIN 26
// const float emptyDistance = 20.93; // cm
// const float fullDistance = 6.35;   // cm

// // DS18B20 (Temperature)
// #define ONE_WIRE_BUS 4
// OneWire oneWire(ONE_WIRE_BUS);
// DallasTemperature tempSensor(&oneWire);

// // pH Sensor
// #define PH_PIN 35
// float phValue = 0;

// // TDS Sensor
// #define TDS_PIN 34
// #define VREF 3.3
// #define SCOUNT 30
// int analogBuffer[SCOUNT];
// int analogBufferIndex = 0;
// float tdsValue = 0;

// // Pump
// #define PUMP_PIN 16
// #define PUMP_PIN 17


// // Timing variables for non-blocking delays
// unsigned long lastSensorUpdate = 0;
// unsigned long lastPumpCheck = 0;
// const unsigned long SENSOR_INTERVAL = 5000;  // 5 seconds for sensor readings
// const unsigned long PUMP_INTERVAL = 200;     // 200ms for pump status (fast response!)

// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// Preferences preferences;
// WebServer server(80);

// bool firebaseReady = false;
// String userUID = "";
// bool configurationMode = false;
// bool pumpInitialized = false;

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   pinMode(TRIG_PIN, OUTPUT);
//   pinMode(ECHO_PIN, INPUT);
  
//   pinMode(PUMP_PIN, OUTPUT);
//   digitalWrite(PUMP_PIN, LOW); // default off

//   // Start DS18B20
//   tempSensor.begin();

//   // Check WiFi creds
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   userUID = preferences.getString("uid", "");
//   preferences.end();

//   startAPMode();

//   if (ssid == "" || password == "" || userUID == "") {
//     Serial.println("❌ Missing credentials. Waiting for setup...");
//     configurationMode = true;
//     return;
//   }

//   connectToWiFi();
//   initializeFirebase();

//   Serial.println("✅ Setup complete!");
// }

// void loop() {
//   server.handleClient();

//   if (configurationMode) return;

//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("❌ WiFi disconnected! Reconnecting...");
//     connectToWiFi();
//     return;
//   }

//   if (!Firebase.ready()) {
//     Serial.println("❌ Firebase not ready, waiting...");
//     delay(2000);
//     return;
//   }

//   unsigned long currentMillis = millis();
//   String base = "/users/" + userUID;
//   String pumpPath = base + "/pumpStatus";

//   // ===== FAST Pump Control Check (every 200ms) =====
//   if (currentMillis - lastPumpCheck >= PUMP_INTERVAL) {
//     lastPumpCheck = currentMillis;
//     handlePumpControl(pumpPath);
//   }

//   // ===== Sensor Readings & Upload (every 5 seconds) =====
//   if (currentMillis - lastSensorUpdate >= SENSOR_INTERVAL) {
//     lastSensorUpdate = currentMillis;
    
//     String alertPath = base + "/alerts/status";

//     // ===== Ultrasonic Water Level =====
//     float avgDistance = measureAverageDistance();
//     float waterPercent = calculateWaterLevel(avgDistance);
//     float liquidHeight = (waterPercent / 100.0) * (emptyDistance - fullDistance);

//     // ===== Temperature (DS18B20) =====
//     tempSensor.requestTemperatures();
//     float temperatureC = tempSensor.getTempCByIndex(0);

//     // ===== pH Sensor (Calibrated) =====
//     float totalVoltage = 0;
//     int validReadings = 0;
//     const int phReadings = 5; // Reduced from 10 to 5 for faster readings

//     for (int i = 0; i < phReadings; i++) {
//       int rawPH = analogRead(PH_PIN);
//       if (rawPH > 0 && rawPH < 4095) {
//         totalVoltage += rawPH * (3.3 / 4095.0);
//         validReadings++;
//       }
//       delay(30); // Reduced from 50ms to 30ms
//     }

//     if (validReadings > 0) {
//       float avgVoltage = totalVoltage / validReadings;
//       phValue = constrain(-5.70 * avgVoltage + (21.34 - 0.7), 0.0, 14.0);
//       Serial.printf("pH Debug: avgVoltage=%.3f V, pH=%.2f\n", avgVoltage, phValue);
//     } else {
//       phValue = 7.0;
//       Serial.println("❌ pH sensor read failed!");
//     }

//     // ===== TDS Sensor =====
//     int rawTDS = analogRead(TDS_PIN);
//     float voltageTDS = rawTDS * (3.3 / 4095.0);
//     tdsValue = (133.42 * voltageTDS * voltageTDS * voltageTDS
//                - 255.86 * voltageTDS * voltageTDS
//                + 857.39 * voltageTDS) * 0.5;

//     // ===== Print Values =====
//     Serial.printf("Distance: %.2f cm | Water: %.2f%% | Height: %.2f cm\n",
//                   avgDistance, waterPercent, liquidHeight);
//     Serial.printf("🌡 Temp: %.2f °C | pH: %.2f | TDS: %.2f ppm\n",
//                   temperatureC, phValue, tdsValue);

//     // ===== Alerts =====
//     String alertStatus = "NORMAL";
//     if (waterPercent < 20.0 && waterPercent > 0.0) alertStatus = "LOW_WATER";
//     else if (waterPercent >= 98.6) alertStatus = "TANK_FULL";

//     Firebase.RTDB.setString(&fbdo, alertPath, alertStatus);
//     if (alertStatus != "NORMAL") Serial.println("🚨 " + alertStatus + " ALERT!");

//     // ===== Upload to Firebase =====
//     bool uploadSuccess = true;
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/percent", waterPercent);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/distance", avgDistance);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/height", liquidHeight);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", temperatureC);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/pH", phValue);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/tds", tdsValue);
//     uploadSuccess &= Firebase.RTDB.setTimestamp(&fbdo, base + "/lastUpdate");

//     if (uploadSuccess) Serial.println("✅ Data uploaded to Firebase");
//     else Serial.println("⚠️ Upload failed");
//   }

//   // Small delay to prevent watchdog issues but keep loop fast
//   delay(50);
// }

// // ===== Improved Pump Control Function =====
// void handlePumpControl(String pumpPath) {
//   // Initialize pump status in Firebase if it doesn't exist
//   if (!pumpInitialized) {
//     if (Firebase.RTDB.getString(&fbdo, pumpPath)) {
//       pumpInitialized = true;
//       Serial.println("✅ Pump status found in Firebase");
//     } else {
//       // Path doesn't exist, create it with default "OFF"
//       if (Firebase.RTDB.setString(&fbdo, pumpPath, "OFF")) {
//         pumpInitialized = true;
//         Serial.println("✅ Pump status initialized to OFF in Firebase");
//       } else {
//         Serial.println("❌ Failed to initialize pump status in Firebase");
//         return;
//       }
//     }
//   }

//   // Read pump status
//   if (Firebase.RTDB.getString(&fbdo, pumpPath)) {
//     String pumpStatus = fbdo.stringData();
//     pumpStatus.trim(); // Remove any whitespace
//     pumpStatus.toUpperCase(); // Ensure uppercase
    
//     // Validate pump status
//     if (pumpStatus == "ON" || pumpStatus == "OFF") {
//       digitalWrite(PUMP_PIN, pumpStatus == "ON" ? HIGH : LOW);
      
//       // Only print status change messages to avoid spam
//       static String lastStatus = "";
//       if (pumpStatus != lastStatus) {
//         Serial.println(pumpStatus == "ON" ? "💧 Pump ON" : "💧 Pump OFF");
//         lastStatus = pumpStatus;
//       }
//     } else {
//       Serial.println("⚠️ Invalid pump status: '" + pumpStatus + "', setting to OFF");
//       digitalWrite(PUMP_PIN, LOW);
//       Firebase.RTDB.setString(&fbdo, pumpPath, "OFF"); // Fix invalid status
//     }
//   } else {
//     // Only show error occasionally to avoid spam
//     static unsigned long lastError = 0;
//     if (millis() - lastError > 10000) { // Show error every 10 seconds max
//       Serial.println("⚠️ Pump status read failed: " + fbdo.errorReason());
//       lastError = millis();
//     }
    
//     // Keep pump OFF for safety if we can't read status
//     digitalWrite(PUMP_PIN, LOW);
//   }
// }

// // ===== Firebase =====
// void initializeFirebase() {
//   config.database_url = DATABASE_URL;
//   config.signer.tokens.legacy_token = DATABASE_SECRET;
//   fbdo.setBSSLBufferSize(4096, 1024);
//   fbdo.setResponseSize(2048);

//   Serial.println("🔥 Initializing Firebase...");
//   Firebase.begin(&config, &auth);
//   Firebase.reconnectWiFi(true);

//   unsigned long startTime = millis();
//   while (!Firebase.ready() && (millis() - startTime) < 30000) {
//     Serial.print(".");
//     delay(1000);
//   }

//   if (Firebase.ready()) {
//     Serial.println("\n✅ Firebase is ready!");
//     firebaseReady = true;
//   } else {
//     Serial.println("\n❌ Firebase failed to init");
//   }
// }

// // ===== WiFi =====
// void startAPMode() {
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP("AquaCare-Setup");
//   Serial.println("📡 SoftAP started: AquaCare-Setup");
//   Serial.println("🌐 Config portal: http://192.168.4.1");

//   server.on("/", HTTP_GET, []() {
//     String html = "<html><body><h2>AquaCare Setup</h2>";
//     html += "<form method='POST' action='/connect'>";
//     html += "WiFi SSID: <input name='ssid'><br>";
//     html += "WiFi Password: <input name='password' type='password'><br>";
//     html += "Firebase UID: <input name='uid'><br>";
//     html += "<input type='submit' value='Save & Connect'>";
//     html += "</form></body></html>";
//     server.send(200, "text/html", html);
//   });

//   server.on("/connect", HTTP_POST, []() {
//     String ssid = server.arg("ssid");
//     String password = server.arg("password");
//     String uid = server.arg("uid");

//     if (ssid != "" && password != "" && uid != "") {
//       preferences.begin("wifi", false);
//       preferences.putString("ssid", ssid);
//       preferences.putString("password", password);
//       preferences.putString("uid", uid);
//       preferences.end();

//       server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
//       delay(2000);
//       ESP.restart();
//     } else {
//       server.send(400, "text/html", "<h3>❌ Error: All fields required!</h3>");
//     }
//   });

//   server.begin();
// }

// void connectToWiFi() {
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   preferences.end();

//   WiFi.begin(ssid.c_str(), password.c_str());
//   Serial.println("📶 Connecting to Wi-Fi: " + ssid);

//   int retries = 0;
//   while (WiFi.status() != WL_CONNECTED && retries < 15) {
//     Serial.print(".");
//     delay(1000);
//     retries++;
//   }

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\n✅ Wi-Fi connected!");
//     Serial.println("📡 IP: " + WiFi.localIP().toString());
//   } else {
//     Serial.println("\n❌ Wi-Fi connect failed. Sticking with AP only");
//   }
// }

// // ===== Ultrasonic =====
// float measureAverageDistance() {
//   int readings = 3; // Reduced from 5 to 3 for faster readings
//   float total = 0;
//   int valid = 0;

//   for (int i = 0; i < readings; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);
//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);
//     if (duration > 0) {
//       float distance = duration * 0.034 / 2.0;
//       if (distance > 2.0 && distance < 400.0) {
//         total += distance;
//         valid++;
//       }
//     }
//     delay(30); // Reduced from 50ms to 30ms
//   }
//   return valid > 0 ? total / valid : -1;
// }

// float calculateWaterLevel(float avgDistance) {
//   if (avgDistance < 0) return -1;
//   if (avgDistance >= emptyDistance - 0.5) return 0.0;
//   if (avgDistance <= fullDistance + 0.5) return 100.0;
//   float waterPercent = ((emptyDistance - avgDistance) / (emptyDistance - fullDistance)) * 100.0;
//   return constrain(waterPercent, 0.0, 100.0);
// }

// -----------------======================================================================== gana sd ni gigamit sd ni nako

// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <WebServer.h>
// #include <Preferences.h>
// #include <OneWire.h>
// #include <DallasTemperature.h>
// #include <ESP32Servo.h>
// #include <HX711.h>

// // Firebase Add-ons
// #include "addons/TokenHelper.h"
// #include "addons/RTDBHelper.h"

// // Firebase credentials
// #define DATABASE_URL "https://aquacare-838df-default-rtdb.firebaseio.com"
// #define DATABASE_SECRET "BPjYiKNgAeY1M6D2OjYeozqWoWlSjF12ONBN2H6g"

// // Ultrasonic sensor pins
// #define TRIG_PIN 32
// #define ECHO_PIN 26
// const float emptyDistance = 20.93; // cm
// const float fullDistance = 6.35;   // cm

// // DS18B20 (Temperature)
// #define ONE_WIRE_BUS 4
// OneWire oneWire(ONE_WIRE_BUS);
// DallasTemperature tempSensor(&oneWire);

// // pH Sensor
// #define PH_PIN 35
// float phValue = 0;

// // TDS Sensor
// #define TDS_PIN 34
// #define VREF 3.3
// #define SCOUNT 30
// int analogBuffer[SCOUNT];
// int analogBufferIndex = 0;
// float tdsValue = 0;

// // Dual Pump Setup
// #define PUMP1_PIN 16
// #define PUMP2_PIN 17

// // Feeding System
// #define SERVO1_PIN 18  // Servo controlling food container
// #define SERVO2_PIN 19  // Servo controlling dump gate
// #define LOADCELL_DOUT_PIN 14
// #define LOADCELL_SCK_PIN 27

// Servo servo1;  // Food container servo
// Servo servo2;  // Dump gate servo
// HX711 scale;

// float LOAD_CELL_CALIBRATION = 1586.0;  // ✅ Calibrated with 10 peso coin (8g)
// bool feedingInProgress = false;
// int targetFeedAmount = 0;

// // Timing variables for non-blocking delays
// unsigned long lastSensorUpdate = 0;
// unsigned long lastPumpCheck = 0;
// unsigned long lastTempCheck = 0;
// unsigned long lastFeedingCheck = 0;
// const unsigned long SENSOR_INTERVAL = 5000;
// const unsigned long PUMP_INTERVAL = 200;
// const unsigned long TEMP_CHECK_INTERVAL = 10000;
// const unsigned long FEEDING_CHECK_INTERVAL = 200;

// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// Preferences preferences;
// WebServer server(80);

// bool firebaseReady = false;
// String userUID = "";
// bool configurationMode = false;
// bool pumpsInitialized = false;
// bool tempSensorFound = false;
// bool feedingSystemInitialized = false;

// // Function to check if temperature sensor is working
// bool checkTemperatureSensor() {
//   tempSensor.setResolution(12);
//   tempSensor.requestTemperatures();
//   delay(750);
  
//   float temp = tempSensor.getTempCByIndex(0);
  
//   if (temp == DEVICE_DISCONNECTED_C || temp == -127.0 || temp < -55.0 || temp > 125.0) {
//     return false;
//   }
  
//   delay(1000);
//   tempSensor.requestTemperatures();
//   delay(750);
//   float temp2 = tempSensor.getTempCByIndex(0);
  
//   if (temp == 27.50 && temp2 == 27.50) {
//     Serial.println("⚠️ Sensor may be stuck at default value");
//   }
  
//   return true;
// }

// // Initialize feeding system
// void initializeFeedingSystem() {
//   Serial.println("🍽️ Initializing feeding system...");
  
//   // Attach servos
//   servo1.attach(SERVO1_PIN);
//   servo2.attach(SERVO2_PIN);
  
//   // Close both servos (adjust angles as needed for your setup)
//   servo1.write(90);   // Closed position for food container
//   servo2.write(0);   // Closed position for dump gate
//   delay(500);
  
//   Serial.println("   Servos initialized");
  
//   // Initialize load cell - EXACT sequence from working test code
//   scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  
//   if (scale.is_ready()) {
//     Serial.println("   ✅ Load cell found!");
//     Serial.print("   Using calibration factor: ");
//     Serial.println(LOAD_CELL_CALIBRATION, 2);
    
//     delay(500);
//     scale.set_scale(LOAD_CELL_CALIBRATION);
//     delay(200);
    
//     Serial.println("   Zeroing scale...");
//     scale.tare();
//     delay(1000);
    
//     Serial.println("   ✅ Scale zeroed!");
    
//     // Test reading
//     float testWeight = scale.get_units(10);
//     Serial.print("   Test reading: ");
//     Serial.print(testWeight, 2);
//     Serial.println(" g");
//   } else {
//     Serial.println("   ❌ Load cell not found!");
//   }
  
//   feedingSystemInitialized = true;
//   Serial.println("✅ Feeding system ready!");
// }

// // Feeding sequence function
// void performFeeding(int targetGrams) {
//   if (!feedingSystemInitialized || feedingInProgress) return;
  
//   feedingInProgress = true;
//   targetFeedAmount = targetGrams;
  
//   Serial.println("\n🍽️ === FEEDING SEQUENCE START ===");
//   Serial.printf("Target amount: %d grams\n", targetGrams);
  
//   // Update status to Firebase
//   String feedPath = "/users/" + userUID + "/feeding/feedNow/status";
//   Firebase.RTDB.setString(&fbdo, feedPath, "dispensing");
  
//   // Step 1: Zero the scale (proper sequence)
//   Serial.println("Step 1: Zeroing scale...");
//   delay(500);
//   scale.tare();
//   delay(1000);  // Wait longer for stable zero reading
  
//   // Step 2: Open Servo 1 (food container)
//   Serial.println("Step 2: Opening food container...");
//   servo1.write(180);  // Open position (adjust angle as needed)
//   delay(500);
  
//   // Step 3: Monitor weight until target reached
//   Serial.println("Step 3: Dispensing food...");
//   float currentWeight = 0;
//   unsigned long startTime = millis();
//   unsigned long timeout = 30000;  // 30 second timeout
  
//   while (currentWeight < targetGrams && (millis() - startTime) < timeout) {
//     if (scale.is_ready()) {
//       // Use get_units(10) for better accuracy (average of 10 readings)
//       currentWeight = scale.get_units(10);
      
//       // Apply deadband - treat anything below 0.5g as zero
//       if (abs(currentWeight) < 0.5) {
//         currentWeight = 0.0;
//       }
      
//       Serial.printf("   Current weight: %.1f g / %d g\n", currentWeight, targetGrams);
      
//       // Upload current weight to Firebase for real-time monitoring
//       String weightPath = "/users/" + userUID + "/feeding/currentWeight";
//       Firebase.RTDB.setFloat(&fbdo, weightPath, currentWeight);
//     }
//     delay(500);  // Slightly longer delay for more stable readings
//   }
  
//   // Step 4: Close Servo 1 (stop dispensing)
//   Serial.println("Step 4: Closing food container...");
//   servo1.write(90);  // Closed position
//   delay(1000);
  
//   Serial.printf("Final weight: %.1f g\n", currentWeight);
  
//   // Step 5: Open Servo 2 (dump into aquarium)
//   Serial.println("Step 5: Dumping food into aquarium...");
//   Firebase.RTDB.setString(&fbdo, feedPath, "dumping");
  
//   servo2.write(90);  // Open position (adjust angle as needed)
//   delay(1000);  // Wait for food to fall

//   Serial.println("   Waiting for all food to fall...");
//   unsigned long dumpStartTime = millis();
//   unsigned long dumpTimeout = 10000;  // 10 second timeout for safety
  
//   while (millis() - dumpStartTime < dumpTimeout) {
//     if (scale.is_ready()) {
//       float remainingWeight = scale.get_units(5);  // Quick check
      
//       Serial.printf("   Remaining on scale: %.2f g\n", remainingWeight);
      
//       // If weight is less than 1g, all food has fallen
//       if (abs(remainingWeight) < 1.0) {
//         Serial.println("   ✓ All food dumped!");
//         break;
//       }
//     }
//     delay(500);  // Check every 500ms
//   }

//   // Extra delay to ensure everything fell
//   delay(1000);
  
//   // Step 6: Close Servo 2
//   Serial.println("Step 6: Closing dump gate...");
//   servo2.write(0);  // Closed position
//   delay(1000);
  
//   // Step 7: Zero scale again for next feeding
//   delay(1000);
//   scale.tare();
//   delay(1000);
  
//   // Update status to completed
//   Firebase.RTDB.setString(&fbdo, feedPath, "completed");
//   Firebase.RTDB.setFloat(&fbdo, "/users/" + userUID + "/feeding/currentWeight", 0);
  
//   Serial.println("✅ === FEEDING COMPLETE ===\n");
  
//   feedingInProgress = false;
// }

// // Check for feeding requests from Firebase
// void checkFeedingRequest() {
//   if (feedingInProgress) return;
  
//   String feedPath = "/users/" + userUID + "/feeding/feedNow";
  
//   if (Firebase.RTDB.get(&fbdo, feedPath)) {
//     if (fbdo.dataType() == "json") {
//       FirebaseJson json;
//       json.setJsonData(fbdo.to<String>());
      
//       FirebaseJsonData statusData;
//       FirebaseJsonData amountData;
      
//       json.get(statusData, "status");
//       json.get(amountData, "amount");
      
//       if (statusData.success && amountData.success) {
//         String status = statusData.to<String>();
//         int amount = amountData.to<int>();
        
//         // Check if this is a new feeding request
//         if (status == "pending" && amount > 0) {
//           Serial.printf("📢 New feeding request: %d grams\n", amount);
//           performFeeding(amount);
//         }
//       }
//     }
//   }
// }

// void setup() {
//   Serial.begin(115200);
//   delay(1000);

//   pinMode(TRIG_PIN, OUTPUT);
//   pinMode(ECHO_PIN, INPUT);
  
//   // Initialize both pumps to OFF
//   pinMode(PUMP1_PIN, OUTPUT);
//   pinMode(PUMP2_PIN, OUTPUT);
//   digitalWrite(PUMP1_PIN, HIGH);
//   digitalWrite(PUMP2_PIN, HIGH);
  
//   Serial.println("💧 Both pumps initialized to OFF (Active LOW relays)");

//   // Start DS18B20
//   Serial.println("🌡 Initializing DS18B20 temperature sensor...");
//   tempSensor.begin();
//   tempSensor.setResolution(12);
//   delay(1000);
  
//   tempSensorFound = checkTemperatureSensor();
//   if (tempSensorFound) {
//     Serial.println("✅ DS18B20 sensor detected and working!");
//     tempSensor.requestTemperatures();
//     delay(750);
//     float testTemp = tempSensor.getTempCByIndex(0);
//     Serial.printf("   Test reading: %.2f °C\n", testTemp);
//   } else {
//     Serial.println("❌ DS18B20 sensor NOT FOUND!");
//   }

//   // Check WiFi creds
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   userUID = preferences.getString("uid", "");
//   preferences.end();

//   startAPMode();

//   if (ssid == "" || password == "" || userUID == "") {
//     Serial.println("❌ Missing credentials. Waiting for setup...");
//     configurationMode = true;
//     return;
//   }

//   connectToWiFi();
//   initializeFirebase();
  
//   // Initialize feeding system after Firebase is ready
//   if (firebaseReady) {
//     initializeFeedingSystem();
//   }

//   Serial.println("✅ Setup complete!");
// }

// void loop() {
//   server.handleClient();

//   if (configurationMode) return;

//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("❌ WiFi disconnected! Reconnecting...");
//     connectToWiFi();
//     return;
//   }

//   if (!Firebase.ready()) {
//     Serial.println("❌ Firebase not ready, waiting...");
//     delay(2000);
//     return;
//   }

//   unsigned long currentMillis = millis();
//   String base = "/users/" + userUID;

//   // ===== FAST Pump Control Check (every 200ms) =====
//   if (currentMillis - lastPumpCheck >= PUMP_INTERVAL) {
//     lastPumpCheck = currentMillis;
//     handleDualPumpControl(base);
//   }

//   // ===== Feeding Check (every 200ms) =====
//   if (currentMillis - lastFeedingCheck >= FEEDING_CHECK_INTERVAL) {
//     lastFeedingCheck = currentMillis;
//     checkFeedingRequest();
//   }

//   // ===== Sensor Readings & Upload (every 5 seconds) =====
//   if (currentMillis - lastSensorUpdate >= SENSOR_INTERVAL) {
//     lastSensorUpdate = currentMillis;
    
//     String alertPath = base + "/alerts/status";

//     // ===== Ultrasonic Water Level =====
//     float avgDistance = measureAverageDistance();
//     float waterPercent = calculateWaterLevel(avgDistance);
//     float liquidHeight = (waterPercent / 100.0) * (emptyDistance - fullDistance);

//     // ===== Temperature (DS18B20) with Error Handling =====
//     float temperatureC = -127.0;
//     bool validTempReading = false;

//     if (tempSensorFound) {
//       tempSensor.requestTemperatures();
//       delay(750);
      
//       temperatureC = tempSensor.getTempCByIndex(0);
      
//       if (temperatureC != DEVICE_DISCONNECTED_C && 
//           temperatureC != -127.0 && 
//           temperatureC >= -55.0 && 
//           temperatureC <= 125.0) {
        
//         static float lastTemp = 0;
//         static int sameReadingCount = 0;
        
//         if (abs(temperatureC - lastTemp) < 0.01) {
//           sameReadingCount++;
//         } else {
//           sameReadingCount = 0;
//         }
//         lastTemp = temperatureC;
        
//         validTempReading = true;
//       } else {
//         Serial.println("⚠️ Invalid temperature reading");
//         tempSensorFound = checkTemperatureSensor();
//       }
//     } else {
//       if (currentMillis - lastTempCheck >= TEMP_CHECK_INTERVAL) {
//         Serial.println("🔍 Attempting to re-detect temperature sensor...");
//         tempSensorFound = checkTemperatureSensor();
//         lastTempCheck = currentMillis;
//         if (tempSensorFound) {
//           Serial.println("✅ Temperature sensor reconnected!");
//         }
//       }
//     }

//     // ===== pH Sensor =====
//     float totalVoltage = 0;
//     int validReadings = 0;
//     const int phReadings = 5;

//     for (int i = 0; i < phReadings; i++) {
//       int rawPH = analogRead(PH_PIN);
//       if (rawPH > 0 && rawPH < 4095) {
//         totalVoltage += rawPH * (3.3 / 4095.0);
//         validReadings++;
//       }
//       delay(30);
//     }

//     if (validReadings > 0) {
//       float avgVoltage = totalVoltage / validReadings;
//       phValue = constrain(-5.70 * avgVoltage + (21.34 - 0.7), 0.0, 14.0);
//       Serial.printf("pH: %.2f\n", phValue);
//     } else {
//       phValue = 7.0;
//     }

//     // ===== TDS Sensor =====
//     int rawTDS = analogRead(TDS_PIN);
//     float voltageTDS = rawTDS * (3.3 / 4095.0);
//     tdsValue = (133.42 * voltageTDS * voltageTDS * voltageTDS
//                - 255.86 * voltageTDS * voltageTDS
//                + 857.39 * voltageTDS) * 0.5;

//     // ===== Print Values =====
//     Serial.printf("Water: %.2f%% | ", waterPercent);
    
//     if (validTempReading) {
//       Serial.printf("Temp: %.2f °C | ", temperatureC);
//     } else {
//       Serial.print("Temp: ERROR | ");
//     }
    
//     Serial.printf("pH: %.2f | TDS: %.2f ppm\n", phValue, tdsValue);

//     // ===== Alerts =====
//     String alertStatus = "NORMAL";
//     if (waterPercent < 20.0 && waterPercent > 0.0) alertStatus = "LOW_WATER";
//     else if (waterPercent >= 98.6) alertStatus = "TANK_FULL";

//     Firebase.RTDB.setString(&fbdo, alertPath, alertStatus);

//     // ===== Upload to Firebase =====
//     bool uploadSuccess = true;
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/percent", waterPercent);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/distance", avgDistance);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/height", liquidHeight);
    
//     if (validTempReading) {
//       uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", temperatureC);
//       uploadSuccess &= Firebase.RTDB.setString(&fbdo, base + "/sensors/temperatureStatus", "OK");
//     } else {
//       uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", -127.0);
//       uploadSuccess &= Firebase.RTDB.setString(&fbdo, base + "/sensors/temperatureStatus", "SENSOR_ERROR");
//     }
    
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/pH", phValue);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/tds", tdsValue);
//     uploadSuccess &= Firebase.RTDB.setTimestamp(&fbdo, base + "/lastUpdate");

//     if (uploadSuccess) Serial.println("✅ Data uploaded");
//     else Serial.println("⚠️ Upload failed");
//   }

//   delay(50);
// }

// // ===== Dual Pump Control =====
// void handleDualPumpControl(String base) {
//   String pump1Path = base + "/pump1Status";
//   String pump2Path = base + "/pump2Status";
  
//   if (!pumpsInitialized) {
//     bool pump1Exists = Firebase.RTDB.getString(&fbdo, pump1Path);
//     bool pump2Exists = Firebase.RTDB.getString(&fbdo, pump2Path);
    
//     if (!pump1Exists) {
//       Firebase.RTDB.setString(&fbdo, pump1Path, "OFF");
//     }
    
//     if (!pump2Exists) {
//       Firebase.RTDB.setString(&fbdo, pump2Path, "OFF");
//     }
    
//     pumpsInitialized = true;
//   }

//   controlSinglePump(pump1Path, PUMP1_PIN, "Pump 1");
//   controlSinglePump(pump2Path, PUMP2_PIN, "Pump 2");
// }

// void controlSinglePump(String pumpPath, int pumpPin, String pumpName) {
//   static String lastPump1Status = "";
//   static String lastPump2Status = "";
//   static String* lastStatus = (pumpPin == PUMP1_PIN) ? &lastPump1Status : &lastPump2Status;
  
//   if (Firebase.RTDB.getString(&fbdo, pumpPath)) {
//     String pumpStatus = fbdo.stringData();
//     pumpStatus.trim();
//     pumpStatus.toUpperCase();
    
//     if (pumpStatus == "ON" || pumpStatus == "OFF") {
//       digitalWrite(pumpPin, pumpStatus == "ON" ? LOW : HIGH);
      
//       if (pumpStatus != *lastStatus) {
//         Serial.println("💧 " + pumpName + (pumpStatus == "ON" ? " ON" : " OFF"));
//         *lastStatus = pumpStatus;
//       }
//     } else {
//       digitalWrite(pumpPin, HIGH);
//       Firebase.RTDB.setString(&fbdo, pumpPath, "OFF");
//     }
//   } else {
//     digitalWrite(pumpPin, HIGH);
//   }
// }

// // ===== Firebase =====
// void initializeFirebase() {
//   config.database_url = DATABASE_URL;
//   config.signer.tokens.legacy_token = DATABASE_SECRET;
//   fbdo.setBSSLBufferSize(4096, 1024);
//   fbdo.setResponseSize(2048);

//   Serial.println("🔥 Initializing Firebase...");
//   Firebase.begin(&config, &auth);
//   Firebase.reconnectWiFi(true);

//   unsigned long startTime = millis();
//   while (!Firebase.ready() && (millis() - startTime) < 30000) {
//     Serial.print(".");
//     delay(1000);
//   }

//   if (Firebase.ready()) {
//     Serial.println("\n✅ Firebase is ready!");
//     firebaseReady = true;
//   } else {
//     Serial.println("\n❌ Firebase failed to init");
//   }
// }

// // ===== WiFi =====
// void startAPMode() {
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP("AquaCare-Setup");
//   Serial.println("📡 SoftAP started: AquaCare-Setup");
//   Serial.println("🌐 Config portal: http://192.168.4.1");

//   server.on("/", HTTP_GET, []() {
//     String html = "<html><body><h2>AquaCare Setup</h2>";
//     html += "<form method='POST' action='/connect'>";
//     html += "WiFi SSID: <input name='ssid'><br>";
//     html += "WiFi Password: <input name='password' type='password'><br>";
//     html += "Firebase UID: <input name='uid'><br>";
//     html += "<input type='submit' value='Save & Connect'>";
//     html += "</form></body></html>";
//     server.send(200, "text/html", html);
//   });

//   server.on("/connect", HTTP_POST, []() {
//     String ssid = server.arg("ssid");
//     String password = server.arg("password");
//     String uid = server.arg("uid");

//     if (ssid != "" && password != "" && uid != "") {
//       preferences.begin("wifi", false);
//       preferences.putString("ssid", ssid);
//       preferences.putString("password", password);
//       preferences.putString("uid", uid);
//       preferences.end();

//       server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
//       delay(2000);
//       ESP.restart();
//     } else {
//       server.send(400, "text/html", "<h3>❌ Error: All fields required!</h3>");
//     }
//   });

//   server.begin();
// }

// void connectToWiFi() {
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   preferences.end();

//   WiFi.begin(ssid.c_str(), password.c_str());
//   Serial.println("📶 Connecting to Wi-Fi: " + ssid);

//   int retries = 0;
//   while (WiFi.status() != WL_CONNECTED && retries < 15) {
//     Serial.print(".");
//     delay(1000);
//     retries++;
//   }

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\n✅ Wi-Fi connected!");
//     Serial.println("📡 IP: " + WiFi.localIP().toString());
//   } else {
//     Serial.println("\n❌ Wi-Fi connect failed");
//   }
// }

// // ===== Ultrasonic =====
// float measureAverageDistance() {
//   int readings = 3;
//   float total = 0;
//   int valid = 0;

//   for (int i = 0; i < readings; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);
//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);
//     if (duration > 0) {
//       float distance = duration * 0.034 / 2.0;
//       if (distance > 2.0 && distance < 400.0) {
//         total += distance;
//         valid++;
//       }
//     }
//     delay(30);
//   }
//   return valid > 0 ? total / valid : -1;
// }

// float calculateWaterLevel(float avgDistance) {
//   if (avgDistance < 0) return -1;
//   if (avgDistance >= emptyDistance - 0.5) return 0.0;
//   if (avgDistance <= fullDistance + 0.5) return 100.0;
//   float waterPercent = ((emptyDistance - avgDistance) / (emptyDistance - fullDistance)) * 100.0;
//   return constrain(waterPercent, 0.0, 100.0);
// }

// ------------------------------------------- 

// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <WebServer.h>
// #include <Preferences.h>
// #include <OneWire.h>
// #include <DallasTemperature.h>
// #include <ESP32Servo.h>
// #include <HX711.h>
// #include <time.h>

// // Firebase Add-ons
// #include "addons/TokenHelper.h"
// #include "addons/RTDBHelper.h"

// // ⭐ IMPROVED NTP Time Configuration
// const char* ntpServers[] = {
//   "pool.ntp.org",
//   "time.nist.gov",
//   "time.google.com",
//   "time.cloudflare.com"
// };

// // Firebase credentials
// #define DATABASE_URL "https://aquacare-838df-default-rtdb.firebaseio.com"
// #define DATABASE_SECRET "BPjYiKNgAeY1M6D2OjYeozqWoWlSjF12ONBN2H6g"

// // Ultrasonic sensor pins
// #define TRIG_PIN 32
// #define ECHO_PIN 26
// const float emptyDistance = 36.1; // cm 20.93 before
// const float fullDistance = 7.00;   // cm 6.35 before

// // DS18B20 (Temperature)
// #define ONE_WIRE_BUS 4
// OneWire oneWire(ONE_WIRE_BUS);
// DallasTemperature tempSensor(&oneWire);

// // pH Sensor
// #define PH_PIN 35
// float phValue = 0;

// // TDS Sensor
// #define TDS_PIN 34
// #define VREF 3.3
// #define SCOUNT 30
// int analogBuffer[SCOUNT];
// int analogBufferIndex = 0;
// float tdsValue = 0;

// // Dual Pump Setup
// #define PUMP1_PIN 16
// #define PUMP2_PIN 17

// // Feeding System
// #define SERVO1_PIN 18
// #define SERVO2_PIN 19
// #define LOADCELL_DOUT_PIN 14
// #define LOADCELL_SCK_PIN 27

// Servo servo1;
// Servo servo2;
// HX711 scale;

// float LOAD_CELL_CALIBRATION = 497.0;
// #define SERVO1_CLOSED 90
// #define SERVO2_CLOSED 105
// #define SERVO2_OPEN 80

// #define OVERSHOOT_MARGIN 0.3
// #define SETTLE_DELAY 500
// #define READING_AVERAGE 20

// bool feedingInProgress = false;
// int targetFeedAmount = 0;

// // ⭐ Schedule tracking
// struct FeedSchedule {
//   String id;
//   String time;
//   int amount;
//   bool enabled;
//   bool triggered;
// };

// std::vector<FeedSchedule> schedules;
// unsigned long lastScheduleCheck = 0;
// const unsigned long SCHEDULE_CHECK_INTERVAL = 10000;
// String lastCheckedDate = "";

// // Timing variables
// unsigned long lastSensorUpdate = 0;
// unsigned long lastPumpCheck = 0;
// unsigned long lastTempCheck = 0;
// unsigned long lastFeedingCheck = 0;
// const unsigned long SENSOR_INTERVAL = 5000;
// const unsigned long PUMP_INTERVAL = 200;
// const unsigned long TEMP_CHECK_INTERVAL = 10000;
// const unsigned long FEEDING_CHECK_INTERVAL = 200;

// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// Preferences preferences;
// WebServer server(80);

// bool firebaseReady = false;
// String userUID = "";
// bool configurationMode = false;
// bool pumpsInitialized = false;
// bool tempSensorFound = false;
// bool feedingSystemInitialized = false;
// bool timeInitialized = false;
// struct tm timeinfo;

// // ⭐ IMPROVED: Initialize NTP time with better reliability
// void initializeTime() {
//   Serial.println("\n⏰ ========== INITIALIZING TIME ==========");
  
//   bool success = false;
  
//   for (int i = 0; i < 4; i++) {
//     Serial.printf("   Trying NTP server: %s\n", ntpServers[i]);
    
//     // Use configTzTime with proper Philippine timezone (PST-8)
//     configTzTime("PST-8", ntpServers[i]);
    
//     // Wait for time sync with shorter timeout per server
//     int retries = 0;
//     while (retries < 10) {  // 10 seconds per server
//       delay(1000);
//       Serial.print(".");
      
//       if (getLocalTime(&timeinfo)) {
//         // Verify the time is reasonable (year > 2020)
//         if (timeinfo.tm_year + 1900 > 2020) {
//           Serial.println();
//           Serial.println("✅ TIME SYNCHRONIZED!");
          
//           char timeStr[64];
//           strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S %A", &timeinfo);
//           Serial.printf("   Current time: %s\n", timeStr);
//           Serial.printf("   Timezone: GMT+8 (Philippines)\n");
//           Serial.println("========================================\n");
          
//           timeInitialized = true;
//           success = true;
//           break;
//         }
//       }
//       retries++;
//     }
    
//     if (success) break;
    
//     Serial.println();
//     Serial.printf("   ⚠️ Failed with %s, trying next server...\n", ntpServers[i]);
//     delay(1000);
//   }
  
//   if (!success) {
//     Serial.println("========================================");
//     Serial.println("❌ FAILED TO GET TIME FROM ALL SERVERS!");
//     Serial.println("   Possible issues:");
//     Serial.println("   1. Check WiFi connection");
//     Serial.println("   2. Router may be blocking NTP (port 123)");
//     Serial.println("   3. Try restarting the ESP32");
//     Serial.println("========================================\n");
//     timeInitialized = false;
//   }
// }

// // ⭐ IMPROVED: Maintain time sync (resync every 6 hours)
// void maintainTimeSync() {
//   static unsigned long lastSync = 0;
//   unsigned long currentMillis = millis();
  
//   // Resync every 6 hours
//   if (currentMillis - lastSync > 6UL * 60UL * 60UL * 1000UL) {
//     Serial.println("\n🔄 Periodic NTP resync (6 hours)...");
//     initializeTime();
//     lastSync = currentMillis;
//   }
// }

// // ⭐ IMPROVED: Get current time in 24-hour format
// String getCurrentTime24() {
//   if (!getLocalTime(&timeinfo)) {
//     Serial.println("⚠️ Failed to get local time");
//     return "";
//   }
  
//   // Verify year is valid
//   if (timeinfo.tm_year + 1900 < 2020) {
//     Serial.println("⚠️ Invalid year, time not synced");
//     timeInitialized = false;
//     return "";
//   }
  
//   char timeStr[6];
//   sprintf(timeStr, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
//   return String(timeStr);
// }

// // ⭐ Get current time in 12-hour format (for display)
// String getCurrentTime12() {
//   if (!getLocalTime(&timeinfo)) {
//     Serial.println("⚠️ Failed to get local time");
//     return "";
//   }
  
//   if (timeinfo.tm_year + 1900 < 2020) {
//     Serial.println("⚠️ Invalid year, time not synced");
//     timeInitialized = false;
//     return "";
//   }
  
//   int hour12 = timeinfo.tm_hour % 12;
//   if (hour12 == 0) hour12 = 12;
//   String ampm = (timeinfo.tm_hour >= 12) ? "PM" : "AM";
  
//   char timeString[20];
//   sprintf(timeString, "%02d:%02d:%02d %s", hour12, timeinfo.tm_min, timeinfo.tm_sec, ampm.c_str());
//   return String(timeString);
// }

// // ⭐ Get current date
// String getCurrentDate() {
//   if (!getLocalTime(&timeinfo)) {
//     Serial.println("⚠️ Failed to get local date");
//     return "";
//   }
  
//   if (timeinfo.tm_year + 1900 < 2020) {
//     Serial.println("⚠️ Invalid year, time not synced");
//     timeInitialized = false;
//     return "";
//   }
  
//   char dateStr[11];
//   sprintf(dateStr, "%04d-%02d-%02d", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);
//   return String(dateStr);
// }

// // ⭐ Convert "8:30 AM" or "14:30" to 24-hour "HH:MM" format
// String convertTo24Hour(String timeStr) {
//   timeStr.trim();
  
//   while (timeStr.indexOf("  ") != -1) {
//     timeStr.replace("  ", " ");
//   }
  
//   Serial.println("   Converting time: '" + timeStr + "'");
  
//   bool hasAMPM = (timeStr.indexOf("AM") != -1 || timeStr.indexOf("PM") != -1 || 
//                   timeStr.indexOf("am") != -1 || timeStr.indexOf("pm") != -1);
  
//   if (!hasAMPM) {
//     int colonPos = timeStr.indexOf(':');
//     if (colonPos > 0) {
//       String hourStr = timeStr.substring(0, colonPos);
//       String minStr = timeStr.substring(colonPos + 1);
      
//       hourStr.trim();
//       minStr.trim();
      
//       String cleanMin = "";
//       for (int i = 0; i < minStr.length() && i < 2; i++) {
//         if (minStr[i] >= '0' && minStr[i] <= '9') {
//           cleanMin += minStr[i];
//         }
//       }
      
//       int hour = hourStr.toInt();
//       int min = cleanMin.toInt();
      
//       if (hour >= 0 && hour <= 23 && min >= 0 && min <= 59) {
//         char formatted[6];
//         sprintf(formatted, "%02d:%02d", hour, min);
//         String result = String(formatted);
//         Serial.println("   → Formatted: " + result);
//         return result;
//       }
//     }
//     Serial.println("   ⚠️ Invalid 24-hour format");
//     return "";
//   }
  
//   bool isPM = (timeStr.indexOf("PM") != -1 || timeStr.indexOf("pm") != -1);
  
//   timeStr.replace("AM", "");
//   timeStr.replace("PM", "");
//   timeStr.replace("am", "");
//   timeStr.replace("pm", "");
//   timeStr.trim();
  
//   int colonPos = timeStr.indexOf(':');
//   if (colonPos == -1) {
//     Serial.println("   ⚠️ No colon found");
//     return "";
//   }
  
//   String hourStr = timeStr.substring(0, colonPos);
//   String minStr = timeStr.substring(colonPos + 1);
  
//   hourStr.trim();
//   minStr.trim();
  
//   int hour = hourStr.toInt();
//   int min = minStr.toInt();
  
//   if (hour < 1 || hour > 12 || min < 0 || min > 59) {
//     Serial.println("   ⚠️ Invalid 12-hour time values");
//     return "";
//   }
  
//   if (isPM && hour != 12) {
//     hour += 12;
//   } else if (!isPM && hour == 12) {
//     hour = 0;
//   }
  
//   char formatted[6];
//   sprintf(formatted, "%02d:%02d", hour, min);
//   String result = String(formatted);
//   Serial.println("   → Converted: " + result);
//   return result;
// }

// // ⭐ Check if schedule time matches current time
// bool isScheduleTime(String scheduleTime, String currentTime) {
//   if (scheduleTime.length() < 5 || currentTime.length() < 5) {
//     Serial.println("⚠️ Invalid time format");
//     return false;
//   }
  
//   int scheduleHour = scheduleTime.substring(0, 2).toInt();
//   int scheduleMin = scheduleTime.substring(3, 5).toInt();
  
//   int currentHour = currentTime.substring(0, 2).toInt();
//   int currentMin = currentTime.substring(3, 5).toInt();
  
//   int scheduleMinutes = scheduleHour * 60 + scheduleMin;
//   int currentMinutes = currentHour * 60 + currentMin;
  
//   int difference = abs(currentMinutes - scheduleMinutes);
  
//   return difference <= 1;
// }

// // ⭐ Load schedules from Firebase
// void loadSchedules() {
//   if (!firebaseReady || userUID == "") {
//     Serial.println("⚠️ Cannot load schedules: Firebase not ready or no UID");
//     return;
//   }
  
//   String schedulePath = "/users/" + userUID + "/feeding/schedules";  // Correct path to access schedules
  
//   Serial.println("\n📅 ========== LOADING SCHEDULES ==========");
//   Serial.println("   Path: " + schedulePath);
  
//   if (Firebase.RTDB.get(&fbdo, schedulePath)) {
//     if (fbdo.dataType() == "json") {
//       FirebaseJson json;
//       json.setJsonData(fbdo.to<String>());
      
//       schedules.clear();  // Clear previous schedules if any
      
//       // Removed json.get(result, "/");  // We no longer need this line.
      
//       size_t len = json.iteratorBegin();  // Start iterating through the schedule data
//       String key, value;
//       int type;
      
//       Serial.printf("   Found %d schedule entries\n", len);
      
//       // Iterate over each schedule entry by key (auto-generated IDs)
//       for (size_t i = 0; i < len; i++) {
//         json.iteratorGet(i, type, key, value);  // Get schedule ID (key) and schedule data (value)
        
//         Serial.println("\n   Processing schedule: " + key);  // Print the schedule ID (auto-generated key)
        
//         FirebaseJson scheduleJson;
//         scheduleJson.setJsonData(value);  // Parse the schedule data (time, amount, etc.)
        
//         FeedSchedule schedule;
//         schedule.id = key;  // Store the auto-generated ID of the schedule
        
//         FirebaseJsonData timeData, amountData, enabledData;
//         scheduleJson.get(timeData, "time");
//         scheduleJson.get(amountData, "amount");
//         scheduleJson.get(enabledData, "enabled");
        
//         if (timeData.success && amountData.success) {
//           String rawTime = timeData.to<String>();
//           Serial.println("   Raw time from Firebase: '" + rawTime + "'");

//           // Convert the time to 24-hour format for ESP32
//           schedule.time = convertTo24Hour(rawTime);
//           schedule.amount = amountData.to<int>();
//           schedule.enabled = enabledData.success ? enabledData.to<bool>() : true;
//           schedule.triggered = false;
          
//           if (schedule.time != "") {
//             schedules.push_back(schedule);  // Add the valid schedule to the list
            
//             // Print out the added schedule details
//             Serial.println("   ✅ ADDED TO SCHEDULE LIST:");
//             Serial.println("      ID: " + schedule.id);
//             Serial.println("      Time (24h): " + schedule.time);
//             Serial.println("      Amount: " + String(schedule.amount) + "g");
//             Serial.println("      Enabled: " + String(schedule.enabled ? "YES" : "NO"));
//           } else {
//             Serial.println("   ❌ SKIPPED - Invalid time conversion");
//           }
//         } else {
//           Serial.println("   ❌ SKIPPED - Missing time or amount data");
//         }
//       }
//       json.iteratorEnd();  // End the iteration through schedules
      
//       Serial.println("\n========================================");
//       Serial.printf("✅ Total valid schedules loaded: %d\n", schedules.size());
      
//       if (schedules.size() > 0) {
//         Serial.println("\n📋 ACTIVE SCHEDULES:");
//         for (int i = 0; i < schedules.size(); i++) {
//           Serial.printf("   %d. %s -> %dg (%s)\n", 
//                        i + 1,
//                        schedules[i].time.c_str(), 
//                        schedules[i].amount,
//                        schedules[i].enabled ? "enabled" : "disabled");
//         }
//       }
//       Serial.println("========================================\n");
//     } else {
//       Serial.printf("   ⚠️ Unexpected data type: %s\n", fbdo.dataType().c_str());
//     }
//   } else {
//     Serial.printf("   ❌ Failed to read schedules: %s\n", fbdo.errorReason().c_str());
//   }
// }

// // ⭐ Check if any schedule should trigger now
// void checkSchedules() {
//   if (!timeInitialized) {
//     static unsigned long lastRetry = 0;
//     if (millis() - lastRetry > 60000) {
//       Serial.println("⚠️ Time not initialized, retrying...");
//       initializeTime();
//       lastRetry = millis();
//     }
//     return;
//   }
  
//   if (schedules.empty()) {
//     static unsigned long lastEmptyWarning = 0;
//     if (millis() - lastEmptyWarning > 60000) {
//       Serial.println("⚠️ No schedules loaded");
//       lastEmptyWarning = millis();
//     }
//     return;
//   }
  
//   if (feedingInProgress) {
//     return;
//   }
  
//   String currentTime = getCurrentTime24();
//   String currentDate = getCurrentDate();
  
//   if (currentTime == "" || currentDate == "") {
//     Serial.println("⚠️ Could not get current time/date");
//     return;
//   }
  
//   static String lastPrintedMinute = "";
//   String currentMinute = currentTime.substring(0, 5);
  
//   if (currentMinute != lastPrintedMinute) {
//     Serial.println("\n⏰ ========== TIME CHECK ==========");
//     Serial.println("   Current: " + currentTime);
//     Serial.println("   Date: " + currentDate);
//     Serial.printf("   Active schedules: %d\n", schedules.size());
    
//     if (!schedules.empty()) {
//       Serial.println("\n   Scheduled feedings:");
//       for (int i = 0; i < schedules.size(); i++) {
//         if (schedules[i].enabled) {
//           Serial.printf("   - %s -> %dg %s\n", 
//                        schedules[i].time.c_str(), 
//                        schedules[i].amount,
//                        schedules[i].triggered ? "(✓ done today)" : "(⏳ pending)");
//         }
//       }
//     }
//     Serial.println("==================================\n");
//     lastPrintedMinute = currentMinute;
//   }
  
//   if (currentDate != lastCheckedDate) {
//     Serial.println("\n🌅 ========== NEW DAY ==========");
//     Serial.println("   Previous date: " + lastCheckedDate);
//     Serial.println("   New date: " + currentDate);
//     Serial.println("   Resetting all schedule triggers...");
    
//     for (auto& schedule : schedules) {
//       schedule.triggered = false;
//     }
//     lastCheckedDate = currentDate;
    
//     Serial.println("✅ All schedules reset for new day");
//     Serial.println("================================\n");
//   }
  
//   for (auto& schedule : schedules) {
//     if (!schedule.enabled) {
//       continue;
//     }
    
//     if (schedule.triggered) {
//       continue;
//     }
    
//     if (isScheduleTime(schedule.time, currentTime)) {
//       Serial.println("\n🔔 ========== SCHEDULE TRIGGERED ==========");
//       Serial.println("   Schedule time: " + schedule.time);
//       Serial.println("   Current time: " + currentTime);
//       Serial.println("   Amount: " + String(schedule.amount) + "g");
//       Serial.println("=========================================\n");
      
//       schedule.triggered = true;
//       performFeeding(schedule.amount);
      
//       String triggerPath = "/users/" + userUID + "/feeding/lastScheduleTrigger";
//       Firebase.RTDB.setString(&fbdo, triggerPath, schedule.time);
//       Firebase.RTDB.setTimestamp(&fbdo, triggerPath + "Time");
      
//       break;
//     }
//   }
// }

// bool checkTemperatureSensor() {
//   tempSensor.setResolution(12);
//   tempSensor.requestTemperatures();
//   delay(750);
  
//   float temp = tempSensor.getTempCByIndex(0);
  
//   if (temp == DEVICE_DISCONNECTED_C || temp == -127.0 || temp < -55.0 || temp > 125.0) {
//     return false;
//   }
  
//   delay(1000);
//   tempSensor.requestTemperatures();
//   delay(750);
//   float temp2 = tempSensor.getTempCByIndex(0);
  
//   if (temp == 27.50 && temp2 == 27.50) {
//     Serial.println("⚠️ Sensor may be stuck at default value");
//   }
  
//   return true;
// }

// float readWeightFast() {
//   if (!scale.is_ready()) {
//     return 0.0;
//   }
  
//   float weight = scale.get_units(3);
  
//   if (weight < 0) {
//     weight = 0.0;
//   }
  
//   return weight;
// }

// float readWeight() {
//   if (!scale.is_ready()) {
//     return 0.0;
//   }
  
//   float weight = scale.get_units(READING_AVERAGE);
  
//   if (weight < 0) {
//     weight = 0.0;
//   }
  
//   return weight;
// }

// void initializeFeedingSystem() {
//   Serial.println("🍽️ Initializing feeding system...");
  
//   Serial.println("   Initializing load cell...");
//   scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  
//   delay(1000);
  
//   if (scale.is_ready()) {
//     Serial.println("   ✅ Load cell connected!");
//     Serial.print("   Using calibration factor: ");
//     Serial.println(LOAD_CELL_CALIBRATION, 2);
    
//     delay(500);
//     scale.set_scale(LOAD_CELL_CALIBRATION);
//     delay(200);
    
//     Serial.println("   Zeroing scale...");
//     scale.tare();
//     delay(1000);
    
//     Serial.println("   ✅ Scale zeroed!");
    
//     float testWeight = readWeight();
//     Serial.print("   Test reading: ");
//     Serial.print(testWeight, 2);
//     Serial.println(" g");
//   } else {
//     Serial.println("   ❌ Load cell not found!");
//     return;
//   }
  
//   Serial.println("   Initializing servos...");
  
//   ESP32PWM::allocateTimer(0);
//   ESP32PWM::allocateTimer(1);
//   ESP32PWM::allocateTimer(2);
//   ESP32PWM::allocateTimer(3);
  
//   servo1.setPeriodHertz(50);
//   servo2.setPeriodHertz(50);
//   servo1.attach(SERVO1_PIN, 500, 2400);
//   servo2.attach(SERVO2_PIN, 500, 2400);
  
//   servo1.write(SERVO1_CLOSED);
//   servo2.write(SERVO2_CLOSED);
//   delay(1000);
//   Serial.println("   ✅ Servos ready");
  
//   feedingSystemInitialized = true;
//   Serial.println("✅ Feeding system ready!");
// }

// void performFeeding(int targetGrams) {
//   if (!feedingSystemInitialized || feedingInProgress) return;
  
//   feedingInProgress = true;
//   targetFeedAmount = targetGrams;
  
//   Serial.println("\n🍽️ === FEEDING SEQUENCE START ===");
//   Serial.printf("Target amount: %d grams\n", targetGrams);
  
//   String feedPath = "/users/" + userUID + "/feeding/feedNow/status";
//   Firebase.RTDB.setString(&fbdo, feedPath, "dispensing");
  
//   Serial.println("Step 1: Raising barrier...");
//   servo2.write(SERVO2_CLOSED);
//   delay(800);
  
//   Serial.println("Step 2: Zeroing scale...");
//   scale.tare();
//   delay(SETTLE_DELAY);
  
//   float zeroCheck = readWeight();
//   Serial.print("   Scale zeroed at: ");
//   Serial.print(zeroCheck, 3);
//   Serial.println(" g");
  
//   Serial.println("Step 3: Dispensing food with controlled wiggle...");
  
//   float weight = 0;
//   float stopWeight = targetGrams - OVERSHOOT_MARGIN;
//   unsigned long startTime = millis();
//   unsigned long timeout = 30000;
  
//   Serial.print("   Will stop at: ");
//   Serial.print(stopWeight, 2);
//   Serial.println(" g (to prevent overshoot)");
  
//   int wiggleCount = 0;
  
//   while (weight < stopWeight) {
//     servo1.write(70);
//     delay(100);
//     servo1.write(110);
//     delay(100);
    
//     wiggleCount++;
    
//     if (wiggleCount % 3 == 0) {
//       weight = readWeightFast();
      
//       Serial.print("   Current: ");
//       Serial.print(weight, 2);
//       Serial.print(" g / Target: ");
//       Serial.print(targetGrams, 2);
//       Serial.print(" g (");
//       Serial.print(wiggleCount);
//       Serial.println(" wiggles)");
      
//       String weightPath = "/users/" + userUID + "/feeding/currentWeight";
//       Firebase.RTDB.setFloat(&fbdo, weightPath, weight);
//     }
    
//     if (millis() - startTime > timeout) {
//       Serial.println("   ⚠️ Timeout! Food may be stuck.");
//       break;
//     }
//   }
  
//   Serial.print("   Total wiggles: ");
//   Serial.println(wiggleCount);
  
//   Serial.println("\nStep 4: Returning to closed position...");
//   servo1.write(SERVO1_CLOSED);
//   delay(100);
  
//   Serial.println("   Waiting for food in flight to land...");
//   delay(1500);
  
//   Serial.println("Step 5: Taking final measurement...");
//   delay(SETTLE_DELAY);
  
//   float reading1 = readWeight();
//   delay(200);
//   float reading2 = readWeight();
//   delay(200);
//   float reading3 = readWeight();
  
//   float finalWeight = (reading1 + reading2 + reading3) / 3.0;
  
//   Serial.println("   Final readings:");
//   Serial.printf("   R1: %.2f g | R2: %.2f g | R3: %.2f g\n", reading1, reading2, reading3);
//   Serial.printf("   ✅ Food measured: %.2f grams\n", finalWeight);
  
//   float accuracy = abs(finalWeight - targetGrams);
//   Serial.printf("   Accuracy: ±%.2f g\n", accuracy);
  
//   Firebase.RTDB.setFloat(&fbdo, "/users/" + userUID + "/feeding/currentWeight", finalWeight);
  
//   Serial.println("\nStep 6: Releasing food to aquarium...");
//   Firebase.RTDB.setString(&fbdo, feedPath, "dumping");
  
//   servo2.write(SERVO2_OPEN);
//   delay(2500);
  
//   Serial.println("Step 7: Waiting before resetting barrier...");
//   delay(1000);
  
//   Serial.println("   Resetting barrier...");
//   servo2.write(SERVO2_CLOSED);
//   delay(800);
  
//   Serial.println("Step 8: Zeroing scale for next feeding...");
//   delay(1000);
//   scale.tare();
//   delay(1000);
  
//   Firebase.RTDB.setString(&fbdo, feedPath, "completed");
//   Firebase.RTDB.setFloat(&fbdo, "/users/" + userUID + "/feeding/lastFedAmount", finalWeight);
//   Firebase.RTDB.setTimestamp(&fbdo, "/users/" + userUID + "/feeding/lastFedTime");
  
//   Serial.println("\n✅ === FEEDING COMPLETE ===");
//   Serial.printf("Dispensed: %.2f g (Target: %d g)\n", finalWeight, targetGrams);
//   Serial.println("================================\n");
  
//   feedingInProgress = false;
// }

// void checkFeedingRequest() {
//   if (feedingInProgress) return;
  
//   String feedPath = "/users/" + userUID + "/feeding/feedNow";
  
//   if (Firebase.RTDB.get(&fbdo, feedPath)) {
//     if (fbdo.dataType() == "json") {
//       FirebaseJson json;
//       json.setJsonData(fbdo.to<String>());
      
//       FirebaseJsonData statusData;
//       FirebaseJsonData amountData;
      
//       json.get(statusData, "status");
//       json.get(amountData, "amount");
      
//       if (statusData.success && amountData.success) {
//         String status = statusData.to<String>();
//         int amount = amountData.to<int>();
        
//         if (status == "pending" && amount > 0) {
//           Serial.printf("📢 New feeding request: %d grams\n", amount);
//           performFeeding(amount);
//         }
//       }
//     }
//   }
// }

// void setup() {
//   Serial.begin(115200);
//   delay(2000);
  
//   Serial.println("\n\n");
//   Serial.println("========================================");
//   Serial.println("   AquaCare ESP32 Starting Up");
//   Serial.println("========================================\n");

//   pinMode(TRIG_PIN, OUTPUT);
//   pinMode(ECHO_PIN, INPUT);
  
//   pinMode(PUMP1_PIN, OUTPUT);
//   pinMode(PUMP2_PIN, OUTPUT);
//   digitalWrite(PUMP1_PIN, HIGH);
//   digitalWrite(PUMP2_PIN, HIGH);
  
//   Serial.println("💧 Both pumps initialized to OFF");

//   Serial.println("🌡 Initializing DS18B20 temperature sensor...");
//   tempSensor.begin();
//   tempSensor.setResolution(12);
//   delay(1000);
  
//   tempSensorFound = checkTemperatureSensor();
//   if (tempSensorFound) {
//     Serial.println("✅ DS18B20 sensor detected!");
//     tempSensor.requestTemperatures();
//     delay(750);
//     float testTemp = tempSensor.getTempCByIndex(0);
//     Serial.printf("   Test reading: %.2f °C\n", testTemp);
//   } else {
//     Serial.println("❌ DS18B20 sensor NOT FOUND!");
//   }

//   // Load WiFi credentials
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   userUID = preferences.getString("uid", "");
//   preferences.end();

//   // Start AP mode for configuration
//   startAPMode();

//   if (ssid == "" || password == "" || userUID == "") {
//     Serial.println("❌ Missing credentials. Waiting for setup...");
//     configurationMode = true;
//     return;
//   }

//   // Connect to WiFi
//   connectToWiFi();
  
//   // CRITICAL: Wait for stable WiFi before time sync
//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("✅ WiFi connected, waiting 3 seconds for stability...");
//     delay(3000);
    
//     // Initialize Firebase FIRST
//     initializeFirebase();
    
//     // Then initialize time (needs stable internet)
//     Serial.println("\n📡 Internet connection stable, syncing time...");
//     initializeTime();
    
//     // Load schedules after time is initialized
//     if (firebaseReady && timeInitialized) {
//       delay(2000);
//       loadSchedules();
//     } else if (!timeInitialized) {
//       Serial.println("⚠️ Schedules will load after time sync succeeds");
//     }
//   } else {
//     Serial.println("❌ WiFi not connected, skipping time sync");
//   }
  
//   // Initialize feeding system
//   if (firebaseReady) {
//     initializeFeedingSystem();
//   }

//   Serial.println("\n========================================");
//   Serial.println("✅ Setup complete!");
//   Serial.println("========================================\n");
// }

// void loop() {
//   server.handleClient();

//   if (configurationMode) return;

//   // Check WiFi connection and retry time sync if needed
//   if (WiFi.status() != WL_CONNECTED) {
//     Serial.println("❌ WiFi disconnected! Reconnecting...");
//     connectToWiFi();
    
//     // If WiFi reconnects, retry time sync
//     if (WiFi.status() == WL_CONNECTED && !timeInitialized) {
//       delay(3000);
//       Serial.println("📡 WiFi restored, attempting time sync...");
//       initializeTime();
      
//       if (timeInitialized && schedules.empty()) {
//         loadSchedules();
//       }
//     }
//     return;
//   }

//   if (!Firebase.ready()) {
//     Serial.println("❌ Firebase not ready, waiting...");
//     delay(2000);
//     return;
//   }

//   unsigned long currentMillis = millis();
//   String base = "/users/" + userUID;

//   // ===== Maintain Time Sync (every 6 hours) =====
//   maintainTimeSync();

//   // ===== FAST Pump Control Check (every 200ms) =====
//   if (currentMillis - lastPumpCheck >= PUMP_INTERVAL) {
//     lastPumpCheck = currentMillis;
//     handleDualPumpControl(base);
//   }

//   // ===== Feeding Check (every 200ms) =====
//   if (currentMillis - lastFeedingCheck >= FEEDING_CHECK_INTERVAL) {
//     lastFeedingCheck = currentMillis;
//     checkFeedingRequest();
//   }

//   // ===== Schedule Check (every 10 seconds) =====
//   if (currentMillis - lastScheduleCheck >= SCHEDULE_CHECK_INTERVAL) {
//     lastScheduleCheck = currentMillis;
//     checkSchedules();
//   }

//   // ===== Periodic schedule reload (every 5 minutes) =====
//   static unsigned long lastScheduleReload = 0;
//   if (currentMillis - lastScheduleReload >= 300000) {
//     lastScheduleReload = currentMillis;
//     Serial.println("\n🔄 Periodic schedule reload...");
//     loadSchedules();
//   }

//   // ===== Sensor Readings & Upload (every 5 seconds) =====
//   if (currentMillis - lastSensorUpdate >= SENSOR_INTERVAL) {
//     lastSensorUpdate = currentMillis;
    
//     String alertPath = base + "/alerts/status";

//     // ===== Ultrasonic Water Level =====
//     float avgDistance = measureAverageDistance();
//     float waterPercent = calculateWaterLevel(avgDistance);
//     float liquidHeight = (waterPercent / 100.0) * (emptyDistance - fullDistance);

//     // ===== Temperature (DS18B20) with Error Handling =====
//     float temperatureC = -127.0;
//     bool validTempReading = false;

//     if (tempSensorFound) {
//       tempSensor.requestTemperatures();
//       delay(750);
      
//       temperatureC = tempSensor.getTempCByIndex(0);
      
//       if (temperatureC != DEVICE_DISCONNECTED_C && 
//           temperatureC != -127.0 && 
//           temperatureC >= -55.0 && 
//           temperatureC <= 125.0) {
        
//         static float lastTemp = 0;
//         static int sameReadingCount = 0;
        
//         if (abs(temperatureC - lastTemp) < 0.01) {
//           sameReadingCount++;
//         } else {
//           sameReadingCount = 0;
//         }
//         lastTemp = temperatureC;
        
//         validTempReading = true;
//       } else {
//         Serial.println("⚠️ Invalid temperature reading");
//         tempSensorFound = checkTemperatureSensor();
//       }
//     } else {
//       if (currentMillis - lastTempCheck >= TEMP_CHECK_INTERVAL) {
//         Serial.println("🔍 Attempting to re-detect temperature sensor...");
//         tempSensorFound = checkTemperatureSensor();
//         lastTempCheck = currentMillis;
//         if (tempSensorFound) {
//           Serial.println("✅ Temperature sensor reconnected!");
//         }
//       }
//     }

//     // ===== pH Sensor =====
//     float totalVoltage = 0;
//     int validReadings = 0;
//     const int phReadings = 5;

//     for (int i = 0; i < phReadings; i++) {
//       int rawPH = analogRead(PH_PIN);
//       if (rawPH > 0 && rawPH < 4095) {
//         totalVoltage += rawPH * (3.3 / 4095.0);
//         validReadings++;
//       }
//       delay(30);
//     }

//     if (validReadings > 0) {
//       float avgVoltage = totalVoltage / validReadings;
//       phValue = constrain(-5.70 * avgVoltage + (21.34 - 0.7), 0.0, 14.0);
//       Serial.printf("pH: %.2f\n", phValue);
//     } else {
//       phValue = 7.0;
//     }

//     // ===== TDS Sensor =====
//     int rawTDS = analogRead(TDS_PIN);
//     float voltageTDS = rawTDS * (3.3 / 4095.0);
//     tdsValue = (133.42 * voltageTDS * voltageTDS * voltageTDS
//                - 255.86 * voltageTDS * voltageTDS
//                + 857.39 * voltageTDS) * 0.5;

//     // ===== Print Values =====
//     Serial.printf("Water: %.2f%% | ", waterPercent);
    
//     if (validTempReading) {
//       Serial.printf("Temp: %.2f °C | ", temperatureC);
//     } else {
//       Serial.print("Temp: ERROR | ");
//     }
    
//     Serial.printf("pH: %.2f | TDS: %.2f ppm\n", phValue, tdsValue);

//     // ===== Alerts =====
//     String alertStatus = "NORMAL";
//     if (waterPercent < 20.0 && waterPercent > 0.0) alertStatus = "LOW_WATER";
//     else if (waterPercent >= 98.6) alertStatus = "TANK_FULL";

//     Firebase.RTDB.setString(&fbdo, alertPath, alertStatus);

//     // ===== Upload to Firebase =====
//     bool uploadSuccess = true;
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/percent", waterPercent);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/distance", avgDistance);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/waterLevel/height", liquidHeight);
    
//     if (validTempReading) {
//       uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", temperatureC);
//       uploadSuccess &= Firebase.RTDB.setString(&fbdo, base + "/sensors/temperatureStatus", "OK");
//     } else {
//       uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/temperature", -127.0);
//       uploadSuccess &= Firebase.RTDB.setString(&fbdo, base + "/sensors/temperatureStatus", "SENSOR_ERROR");
//     }
    
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/pH", phValue);
//     uploadSuccess &= Firebase.RTDB.setFloat(&fbdo, base + "/sensors/tds", tdsValue);
//     uploadSuccess &= Firebase.RTDB.setTimestamp(&fbdo, base + "/lastUpdate");

//     if (uploadSuccess) Serial.println("✅ Data uploaded");
//     else Serial.println("⚠️ Upload failed");
//   }

//   delay(50);
// }

// // ===== Dual Pump Control =====
// // void handleDualPumpControl(String base) {
// //   String pump1Path = base + "/pump1Status";
// //   String pump2Path = base + "/pump2Status";
  
// //   if (!pumpsInitialized) {
// //     bool pump1Exists = Firebase.RTDB.getString(&fbdo, pump1Path);
// //     bool pump2Exists = Firebase.RTDB.getString(&fbdo, pump2Path);
    
// //     if (!pump1Exists) {
// //       Firebase.RTDB.setString(&fbdo, pump1Path, "OFF");
// //     }
    
// //     if (!pump2Exists) {
// //       Firebase.RTDB.setString(&fbdo, pump2Path, "OFF");
// //     }
    
// //     pumpsInitialized = true;
// //   }

// //   controlSinglePump(pump1Path, PUMP1_PIN, "Pump 1");
// //   controlSinglePump(pump2Path, PUMP2_PIN, "Pump 2");
// // }

// void handleDualPumpControl(String base) {
//   String pump1Path = base + "/pump1Status";
//   String pump2Path = base + "/pump2Status";
  
//   if (!pumpsInitialized) {
//     bool pump1Exists = Firebase.RTDB.getString(&fbdo, pump1Path);
//     bool pump2Exists = Firebase.RTDB.getString(&fbdo, pump2Path);
    
//     if (!pump1Exists) {
//       Firebase.RTDB.setString(&fbdo, pump1Path, "OFF");
//       Serial.println("📝 Initialized pump1Status to OFF");
//     }
    
//     if (!pump2Exists) {
//       Firebase.RTDB.setString(&fbdo, pump2Path, "OFF");
//       Serial.println("📝 Initialized pump2Status to OFF");
//     }
    
//     pumpsInitialized = true;
//   }

//   // Control Pump 1
//   if (Firebase.RTDB.getString(&fbdo, pump1Path)) {
//     String status = fbdo.stringData();
//     status.trim();
//     status.toUpperCase();
    
//     if (status == "ON") {
//       digitalWrite(PUMP1_PIN, LOW);  // Turn ON
//       Serial.println("💧 Pump 1 (Drain): ON");
//     } else {
//       digitalWrite(PUMP1_PIN, HIGH); // Turn OFF
//       Serial.println("💧 Pump 1 (Drain): OFF");
//     }
//   }

//   // Control Pump 2
//   if (Firebase.RTDB.getString(&fbdo, pump2Path)) {
//     String status = fbdo.stringData();
//     status.trim();
//     status.toUpperCase();
    
//     if (status == "ON") {
//       digitalWrite(PUMP2_PIN, LOW);  // Turn ON
//       Serial.println("💧 Pump 2 (Fill): ON");
//     } else {
//       digitalWrite(PUMP2_PIN, HIGH); // Turn OFF
//       Serial.println("💧 Pump 2 (Fill): OFF");
//     }
//   }
// }

// // void controlSinglePump(String pumpPath, int pumpPin, String pumpName) {
// //   static String lastPump1Status = "";
// //   static String lastPump2Status = "";
// //   static String* lastStatus = (pumpPin == PUMP1_PIN) ? &lastPump1Status : &lastPump2Status;
  
// //   if (Firebase.RTDB.getString(&fbdo, pumpPath)) {
// //     String pumpStatus = fbdo.stringData();
// //     pumpStatus.trim();
// //     pumpStatus.toUpperCase();
    
// //     if (pumpStatus == "ON" || pumpStatus == "OFF") {
// //       digitalWrite(pumpPin, pumpStatus == "ON" ? LOW : HIGH);
      
// //       if (pumpStatus != *lastStatus) {
// //         Serial.println("💧 " + pumpName + (pumpStatus == "ON" ? " ON" : " OFF"));
// //         *lastStatus = pumpStatus;
// //       }
// //     } else {
// //       digitalWrite(pumpPin, HIGH);
// //       Firebase.RTDB.setString(&fbdo, pumpPath, "OFF");
// //     }
// //   } else {
// //     digitalWrite(pumpPin, HIGH);
// //   }
// // }

// // ===== Firebase =====
// void initializeFirebase() {
//   config.database_url = DATABASE_URL;
//   config.signer.tokens.legacy_token = DATABASE_SECRET;
//   fbdo.setBSSLBufferSize(4096, 1024);
//   fbdo.setResponseSize(2048);

//   Serial.println("🔥 Initializing Firebase...");
//   Firebase.begin(&config, &auth);
//   Firebase.reconnectWiFi(true);

//   unsigned long startTime = millis();
//   while (!Firebase.ready() && (millis() - startTime) < 30000) {
//     Serial.print(".");
//     delay(1000);
//   }

//   if (Firebase.ready()) {
//     Serial.println("\n✅ Firebase is ready!");
//     firebaseReady = true;
//   } else {
//     Serial.println("\n❌ Firebase failed to init");
//   }
// }

// // ===== WiFi =====
// void startAPMode() {
//   WiFi.mode(WIFI_AP_STA);
//   WiFi.softAP("AquaCare-Setup");
//   Serial.println("📡 SoftAP started: AquaCare-Setup");
//   Serial.println("🌐 Config portal: http://192.168.4.1");

//   server.on("/", HTTP_GET, []() {
//     String html = "<html><body><h2>AquaCare Setup</h2>";
//     html += "<form method='POST' action='/connect'>";
//     html += "WiFi SSID: <input name='ssid'><br>";
//     html += "WiFi Password: <input name='password' type='password'><br>";
//     html += "Firebase UID: <input name='uid'><br>";
//     html += "<input type='submit' value='Save & Connect'>";
//     html += "</form></body></html>";
//     server.send(200, "text/html", html);
//   });

//   server.on("/connect", HTTP_POST, []() {
//     String ssid = server.arg("ssid");
//     String password = server.arg("password");
//     String uid = server.arg("uid");

//     if (ssid != "" && password != "" && uid != "") {
//       preferences.begin("wifi", false);
//       preferences.putString("ssid", ssid);
//       preferences.putString("password", password);
//       preferences.putString("uid", uid);
//       preferences.end();

//       server.send(200, "text/html", "<h3>✅ Saved! Rebooting...</h3>");
//       delay(2000);
//       ESP.restart();
//     } else {
//       server.send(400, "text/html", "<h3>❌ Error: All fields required!</h3>");
//     }
//   });

//   server.begin();
// }

// void connectToWiFi() {
//   preferences.begin("wifi", true);
//   String ssid = preferences.getString("ssid", "");
//   String password = preferences.getString("password", "");
//   preferences.end();

//   WiFi.begin(ssid.c_str(), password.c_str());
//   Serial.println("📶 Connecting to Wi-Fi: " + ssid);

//   int retries = 0;
//   while (WiFi.status() != WL_CONNECTED && retries < 15) {
//     Serial.print(".");
//     delay(1000);
//     retries++;
//   }

//   if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\n✅ Wi-Fi connected!");
//     Serial.println("📡 IP: " + WiFi.localIP().toString());
//   } else {
//     Serial.println("\n❌ Wi-Fi connect failed");
//   }
// }

// // ===== Ultrasonic =====
// float measureAverageDistance() {
//   int readings = 3;
//   float total = 0;
//   int valid = 0;

//   for (int i = 0; i < readings; i++) {
//     digitalWrite(TRIG_PIN, LOW);
//     delayMicroseconds(2);
//     digitalWrite(TRIG_PIN, HIGH);
//     delayMicroseconds(10);
//     digitalWrite(TRIG_PIN, LOW);

//     long duration = pulseIn(ECHO_PIN, HIGH, 30000);
//     if (duration > 0) {
//       float distance = duration * 0.034 / 2.0;
//       if (distance > 2.0 && distance < 400.0) {
//         total += distance;
//         valid++;
//       }
//     }
//     delay(30);
//   }
//   return valid > 0 ? total / valid : -1;
// }

// float calculateWaterLevel(float avgDistance) {
//   if (avgDistance < 0) return -1;
//   if (avgDistance >= emptyDistance - 0.5) return 0.0;
//   if (avgDistance <= fullDistance + 0.5) return 100.0;
//   float waterPercent = ((emptyDistance - avgDistance) / (emptyDistance - fullDistance)) * 100.0;
//   return constrain(waterPercent, 0.0, 100.0);
// }

// babaw gamit last

#include <Arduino.h>

// ========== PIN CONFIGURATION ==========
#define TRIG_PIN 32
#define ECHO_PIN 26
#define PUMP1_PIN 16  // Drain pump
#define PUMP2_PIN 17  // Fill pump

// ========== CALIBRATION VALUES (ADJUST THESE) ==========
float emptyDistance = 36.1;  // Distance when tank is EMPTY (cm)
float fullDistance = 7.00;   // Distance when tank is FULL (cm) // 6.35

// ========== GLOBAL VARIABLES ==========
bool calibrationMode = true;
float currentWaterLevel = 0.0;
float currentDistance = 0.0;

// ========== ULTRASONIC FUNCTIONS ==========
float measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration > 0) {
    float distance = duration * 0.034 / 2.0;
    if (distance > 2.0 && distance < 400.0) {
      return distance;
    }
  }
  return -1;
}

float measureAverageDistance(int samples = 5) {
  float total = 0;
  int valid = 0;
  
  for (int i = 0; i < samples; i++) {
    float dist = measureDistance();
    if (dist > 0) {
      total += dist;
      valid++;
    }
    delay(50);
  }
  
  return valid > 0 ? total / valid : -1;
}

float calculateWaterLevel(float distance) {
  if (distance < 0) return -1;
  if (distance >= emptyDistance - 0.5) return 0.0;
  if (distance <= fullDistance + 0.5) return 100.0;
  
  float waterPercent = ((emptyDistance - distance) / (emptyDistance - fullDistance)) * 100.0;
  return constrain(waterPercent, 0.0, 100.0);
}

// ========== PUMP CONTROL ==========
void drainPumpON() {
  digitalWrite(PUMP1_PIN, LOW);
  Serial.println("🔵 DRAIN PUMP: ON");
}

void drainPumpOFF() {
  digitalWrite(PUMP1_PIN, HIGH);
  Serial.println("🔵 DRAIN PUMP: OFF");
}

void fillPumpON() {
  digitalWrite(PUMP2_PIN, LOW);
  Serial.println("🟢 FILL PUMP: ON");
}

void fillPumpOFF() {
  digitalWrite(PUMP2_PIN, HIGH);
  Serial.println("🟢 FILL PUMP: OFF");
}

void allPumpsOFF() {
  drainPumpOFF();
  fillPumpOFF();
}

// ========== WATER LEVEL MONITORING ==========
void updateWaterLevel() {
  currentDistance = measureAverageDistance(3);
  currentWaterLevel = calculateWaterLevel(currentDistance);
  
  Serial.println("\n📊 ========== WATER LEVEL ==========");
  Serial.printf("   Distance: %.2f cm\n", currentDistance);
  Serial.printf("   Water Level: %.2f%%\n", currentWaterLevel);
  Serial.printf("   Empty = %.2f cm | Full = %.2f cm\n", emptyDistance, fullDistance);
  Serial.println("====================================\n");
}

// ========== WATER CHANGE FUNCTION ==========
void performWaterChange(float changePercent) {
  if (changePercent <= 0 || changePercent > 100) {
    Serial.println("❌ Invalid percentage! Use 1-100%");
    return;
  }
  
  Serial.println("\n💧 ========================================");
  Serial.printf("   WATER CHANGE: %.0f%%\n", changePercent);
  Serial.println("========================================\n");
  
  // Step 1: Get initial water level
  updateWaterLevel();
  float initialLevel = currentWaterLevel;
  
  if (initialLevel < 20.0) {
    Serial.println("⚠️ Water level too low to drain safely!");
    return;
  }
  
  // Calculate target drain level
  float targetDrainLevel = initialLevel - changePercent;
  if (targetDrainLevel < 0) targetDrainLevel = 0;
  
  Serial.println("🔽 PHASE 1: DRAINING");
  Serial.printf("   Initial: %.2f%%\n", initialLevel);
  Serial.printf("   Target: %.2f%% (drain %.2f%%)\n", targetDrainLevel, changePercent);
  Serial.println("========================================\n");
  
  // Step 2: Drain water
  drainPumpON();
  
  unsigned long drainStartTime = millis();
  bool drainComplete = false;
  
  while (!drainComplete) {
    delay(1000);  // Check every second
    updateWaterLevel();
    
    // Check if we reached target or lower
    if (currentWaterLevel <= targetDrainLevel + 2.0) {  // +2% tolerance
      drainPumpOFF();
      drainComplete = true;
      
      unsigned long drainTime = (millis() - drainStartTime) / 1000;
      Serial.println("\n✅ DRAINING COMPLETE!");
      Serial.printf("   Time taken: %lu seconds\n", drainTime);
      Serial.printf("   Final level: %.2f%%\n", currentWaterLevel);
      Serial.printf("   Drained: %.2f%%\n", initialLevel - currentWaterLevel);
    }
    
    // Safety timeout (5 minutes)
    if (millis() - drainStartTime > 300000) {
      drainPumpOFF();
      Serial.println("\n⚠️ DRAIN TIMEOUT! Pump stopped for safety.");
      return;
    }
    
    // Safety check - don't drain below 5%
    if (currentWaterLevel < 5.0) {
      drainPumpOFF();
      Serial.println("\n⚠️ MINIMUM WATER LEVEL REACHED! Stopping drain.");
      break;
    }
  }
  
  delay(3000);  // Wait 3 seconds between drain and fill
  
  // Step 3: Refill water
  Serial.println("\n🔼 PHASE 2: REFILLING");
  Serial.printf("   Current: %.2f%%\n", currentWaterLevel);
  Serial.printf("   Target: %.2f%% (fill %.2f%%)\n", initialLevel, changePercent);
  Serial.println("========================================\n");
  
  fillPumpON();
  
  unsigned long fillStartTime = millis();
  bool fillComplete = false;
  
  while (!fillComplete) {
    delay(1000);  // Check every second
    updateWaterLevel();
    
    // Check if we reached initial level
    if (currentWaterLevel >= initialLevel - 2.0) {  // -2% tolerance
      fillPumpOFF();
      fillComplete = true;
      
      unsigned long fillTime = (millis() - fillStartTime) / 1000;
      Serial.println("\n✅ REFILLING COMPLETE!");
      Serial.printf("   Time taken: %lu seconds\n", fillTime);
      Serial.printf("   Final level: %.2f%%\n", currentWaterLevel);
      Serial.printf("   Refilled: %.2f%%\n", currentWaterLevel - targetDrainLevel);
    }
    
    // Safety timeout (5 minutes)
    if (millis() - fillStartTime > 300000) {
      fillPumpOFF();
      Serial.println("\n⚠️ FILL TIMEOUT! Pump stopped for safety.");
      return;
    }
    
    // Safety check - don't overfill
    if (currentWaterLevel > 98.0) {
      fillPumpOFF();
      Serial.println("\n⚠️ MAXIMUM WATER LEVEL REACHED! Stopping fill.");
      break;
    }
  }
  
  // Step 4: Summary
  Serial.println("\n💧 ========================================");
  Serial.println("   WATER CHANGE COMPLETE!");
  Serial.println("========================================");
  Serial.printf("   Started at: %.2f%%\n", initialLevel);
  Serial.printf("   Drained to: %.2f%%\n", targetDrainLevel);
  Serial.printf("   Ended at: %.2f%%\n", currentWaterLevel);
  Serial.println("========================================\n");
}

// ========== CALIBRATION MODE ==========
void runCalibrationMode() {
  Serial.println("\n🔧 ========================================");
  Serial.println("   CALIBRATION MODE");
  Serial.println("========================================");
  Serial.println("Commands:");
  Serial.println("  'r' - Read current distance");
  Serial.println("  'e' - Set current distance as EMPTY");
  Serial.println("  'f' - Set current distance as FULL");
  Serial.println("  's' - Show current calibration");
  Serial.println("  'd' - Done (exit calibration)");
  Serial.println("========================================\n");
}

void handleCalibrationCommands() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    
    if (cmd == 'r') {
      float dist = measureAverageDistance(5);
      Serial.println("\n📏 READING DISTANCE...");
      Serial.printf("   Distance: %.2f cm\n", dist);
      Serial.printf("   Water Level: %.2f%%\n\n", calculateWaterLevel(dist));
    }
    else if (cmd == 'e') {
      float dist = measureAverageDistance(5);
      emptyDistance = dist;
      Serial.println("\n✅ EMPTY distance set!");
      Serial.printf("   Empty = %.2f cm\n\n", emptyDistance);
    }
    else if (cmd == 'f') {
      float dist = measureAverageDistance(5);
      fullDistance = dist;
      Serial.println("\n✅ FULL distance set!");
      Serial.printf("   Full = %.2f cm\n\n", fullDistance);
    }
    else if (cmd == 's') {
      Serial.println("\n⚙️ CURRENT CALIBRATION:");
      Serial.printf("   Empty = %.2f cm\n", emptyDistance);
      Serial.printf("   Full = %.2f cm\n", fullDistance);
      Serial.printf("   Range = %.2f cm\n\n", emptyDistance - fullDistance);
    }
    else if (cmd == 'd') {
      calibrationMode = false;
      Serial.println("\n✅ Calibration saved! Entering test mode...\n");
      delay(1000);
      runTestMode();
    }
  }
}

// ========== TEST MODE ==========
void runTestMode() {
  Serial.println("\n🧪 ========================================");
  Serial.println("   WATER CHANGE TEST MODE");
  Serial.println("========================================");
  Serial.println("Commands:");
  Serial.println("  'l' - Check water level");
  Serial.println("  '20' - 20% water change");
  Serial.println("  '30' - 30% water change");
  Serial.println("  '50' - 50% water change");
  Serial.println("  'drain' - Manual drain (hold pump on)");
  Serial.println("  'fill' - Manual fill (hold pump on)");
  Serial.println("  'stop' - Stop all pumps");
  Serial.println("  'cal' - Return to calibration");
  Serial.println("========================================\n");
}

void handleTestCommands() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();
    
    if (cmd == "l") {
      updateWaterLevel();
    }
    else if (cmd == "20") {
      performWaterChange(20.0);
    }
    else if (cmd == "30") {
      performWaterChange(30.0);
    }
    else if (cmd == "50") {
      performWaterChange(50.0);
    }
    else if (cmd == "drain") {
      Serial.println("🔵 Manual drain - type 'stop' to end");
      drainPumpON();
    }
    else if (cmd == "fill") {
      Serial.println("🟢 Manual fill - type 'stop' to end");
      fillPumpON();
    }
    else if (cmd == "stop") {
      allPumpsOFF();
      Serial.println("⏹️ All pumps stopped");
    }
    else if (cmd == "cal") {
      calibrationMode = true;
      allPumpsOFF();
      runCalibrationMode();
    }
    else {
      // Try parsing as percentage
      int percent = cmd.toInt();
      if (percent > 0 && percent <= 100) {
        performWaterChange(percent);
      } else {
        Serial.println("❌ Unknown command: " + cmd);
      }
    }
  }
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n\n");
  Serial.println("╔════════════════════════════════════════╗");
  Serial.println("║  WATER LEVEL & WATER CHANGE TEST      ║");
  Serial.println("║  AquaCare ESP32                        ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  // Initialize pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(PUMP1_PIN, OUTPUT);
  pinMode(PUMP2_PIN, OUTPUT);
  
  // Turn off both pumps
  allPumpsOFF();
  
  Serial.println("✅ Hardware initialized");
  Serial.println("✅ Pumps set to OFF\n");
  
  runCalibrationMode();
}

// ========== MAIN LOOP ==========
void loop() {
  if (calibrationMode) {
    handleCalibrationCommands();
  } else {
    handleTestCommands();
  }
  
  delay(100);
}