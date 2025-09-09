#include <WiFi.h>
#include <WebServer.h>
#include "RTClib.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ------------------- WiFi -------------------
const char* SSID = "Wokwi-GUEST";
const char* password = "";

// ------------------- OpenAI API -------------------
const char* openaiApiKey = "b453666eb3d04c1fa7c608375d88f7fc"; // свій ключ

// ------------------- RTC, Sensors -------------------
RTC_DS1307 rtc;
const int GAS_PIN = 34;
const int POT_PIN = 35;
WebServer server(80);

// ------------------- OLED -------------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
TwoWire I2COLED = TwoWire(1);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &I2COLED);

// ------------------- Дані -------------------
String dataValue = "Loading...";
String recommendation = "No recommendation yet";

// ------------------- HTML -------------------
void sendHtml() {
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html lang="uk">
  <head>
    <meta charset="UTF-8">
    <title>Моніторинг транспорту</title>
    <style>
      body {
        font-family: Arial, sans-serif;
        margin: 0; padding: 0;
        background: #f4f6f9;
      }
      header {
        background: #0057b7;
        color: white;
        padding: 15px;
        text-align: center;
        border-bottom: 5px solid #ffd700;
      }
      h1 { margin: 0; font-size: 22px; }
      main { padding: 20px; }
      table {
        width: 100%;
        border-collapse: collapse;
        margin-bottom: 20px;
        background: white;
        border-radius: 8px;
        overflow: hidden;
        box-shadow: 0 2px 5px rgba(0,0,0,0.1);
      }
      table th, table td {
        padding: 12px;
        border-bottom: 1px solid #ddd;
        text-align: left;
      }
      table th {
        background: #0057b7;
        color: white;
      }
      .forecast {
        padding: 15px;
        background: white;
        border-radius: 8px;
        box-shadow: 0 2px 5px rgba(0,0,0,0.1);
        margin-bottom: 20px;
      }
      button {
        background: #ffd700;
        color: #000;
        padding: 12px 20px;
        border: none;
        border-radius: 6px;
        font-size: 16px;
        cursor: pointer;
        font-weight: bold;
      }
      button:hover { background: #e6c200; }
      footer {
        text-align: center;
        padding: 10px;
        font-size: 12px;
        background: #eee;
        margin-top: 20px;
      }
    </style>
    <script>
      async function refreshData() {
        const response = await fetch('/');
        const text = await response.text();
        document.open();
        document.write(text);
        document.close();
      }
      setInterval(refreshData, 5000); // автооновлення кожні 5 сек
    </script>
  </head>
  <body>
    <header>
      <h1>Державна система моніторингу транспорту</h1>
    </header>
    <main>
      <h2>Поточні дані</h2>
      <table>
        <tr><th>Час</th><td>)rawliteral";
  
  html += dataValue;
  
  html += R"rawliteral(</td></tr>
      </table>
      <div class="forecast">
        <h2>Прогноз заповненості</h2>
        <p>)rawliteral";
  
  html += recommendation;
  
  html += R"rawliteral(</p>
      </div>
      <form action='/update' method='POST'>
        <button name='value' value='rec'>Отримати прогноз від ШІ</button>
      </form>
    </main>
    <footer>
      &copy; 2025 Міністерство цифрової інфраструктури України
    </footer>
  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}


void handleRoot() { sendHtml(); }

// ------------------- GPT запит -------------------
void request_gpt(String prompt) {
  DynamicJsonDocument jsonDocument(2048);
  jsonDocument["model"] = "gpt-3.5-turbo";
  JsonArray messages = jsonDocument.createNestedArray("messages");

  JsonObject sys = messages.createNestedObject();
  sys["role"] = "system";
  sys["content"] = "You are an AI system that analyzes bus transport data (air quality, passenger count) and predicts occupancy.";

  JsonObject usr = messages.createNestedObject();
  usr["role"] = "user";
  usr["content"] = prompt;

  HTTPClient http;
  String apiUrl = "https://artificialintelligence.openai.azure.com/openai/deployments/test/chat/completions?api-version=2023-05-15";
  http.begin(apiUrl);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("api-key", openaiApiKey);

  String body;
  serializeJson(jsonDocument, body);

  int httpCode = http.POST(body);
  if (httpCode == 200) {
    String response = http.getString();
    DynamicJsonDocument resDoc(8192);
    deserializeJson(resDoc, response);
    recommendation = resDoc["choices"][0]["message"]["content"].as<String>();
    Serial.println("AI Recommendation: " + recommendation);
  } else {
    recommendation = "Failed: " + String(httpCode);
    Serial.println(recommendation);
  }
  http.end();
}

void handleUpdate() {
  if (server.hasArg("value")) {
    if (server.arg("value") == "rec") {
      request_gpt("Analyze bus transport data:\n" + dataValue);
    }
  }
  sendHtml();
}

// ------------------- Gas Sensor -------------------
const float VCC = 3.3;
const float RL = 10000.0; // 10kΩ

float getGasPPM() {
  int adc = analogRead(GAS_PIN);
  float voltage = adc * (VCC / 4095.0);

  if (voltage <= 0.1) voltage = 0.1;
  float Rs = (VCC - voltage) * RL / voltage;

  float R0 = 8500.0;
  float ratio = Rs / R0;

  float a = -2.3, b = 0.72;
  float ppm_log = a * log10(ratio) + b;
  float ppm = pow(10, ppm_log);

  if (ppm < 0) ppm = 0;
  return ppm;
}

// ------------------- SETUP -------------------
void setup() {
  Serial.begin(115200);

  // RTC
  Wire.begin(21, 22);
  if (!rtc.begin()) Serial.println("Couldn't find RTC");

  // OLED
  I2COLED.begin(14, 12);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("SSD1306 fail");
  display.clearDisplay();

  // WiFi
  WiFi.begin(SSID, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nConnected, IP: " + WiFi.localIP().toString());

  // WebServer
  server.on("/", handleRoot);
  server.on("/update", handleUpdate);
  server.begin();
}

// ------------------- LOOP -------------------
void loop() {
  server.handleClient();

  // RTC
  DateTime now = rtc.now();
  String Time = String(now.hour()) + ":" + String(now.minute()) + ":" + String(now.second());

  // Gas
  float gasPPM = getGasPPM();
  String Gas = String(gasPPM, 1) + " ppm";

  // Potentiometer → passengers
  int potValue = analogRead(POT_PIN);
  int passengers = map(potValue, 0, 4095, 0, 50); // 0–50 людей
  String Passengers = String(passengers) + " ppl";

  // Формуємо дані
  dataValue = "Time: " + Time + "\n" +
              "Passengers: " + Passengers + "\n" +
              "Gas: " + Gas + "\n";

  // OLED
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0,0);
  display.println("Bus Monitor");
  display.println("Time: " + Time);
  display.println("Passengers: " + Passengers);
  display.println("Gas: " + Gas);
  display.display();

  delay(1000);
}
