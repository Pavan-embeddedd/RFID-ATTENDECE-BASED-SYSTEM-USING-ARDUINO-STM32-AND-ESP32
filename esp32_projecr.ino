#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// ==========================================================
// 1. ESP32 Wi-Fi Access Point Settings (Keep unchanged)
// ==========================================================
const char* AP_SSID = "B.V.N";
const char* AP_PASS = "8919284083";

// ==========================================================
// 2. Laptop Node.js Server Endpoint
//    IMPORTANT: Connect your laptop to "esp32_test" Wi-Fi,
//    then run `ipconfig` or check the Node.js startup log
//    to verify your laptop's IPv4 address (usually 192.168.4.2).
// ==========================================================
const char* SERVER_URL = "http://192.168.4.2:3000/api/attendance";

// ==========================================================
// 3. UART2 from STM32 (One-Way: STM32 PA9 TX -> ESP32 GPIO16 RX2)
// ==========================================================
static const int STM32_RX_PIN = 16;
static const int STM32_TX_PIN = 17; // Not used for transmission to STM32
static const unsigned long STM32_BAUD = 9600;

WebServer server(80);

// Simple retry queue so events are not lost if server is temporarily unreachable
static const int MAX_QUEUE = 20;
String eventQueue[MAX_QUEUE];
int queueHead = 0;
int queueCount = 0;
unsigned long lastRetryMs = 0;
const unsigned long RETRY_INTERVAL_MS = 3000;

String uartBuffer = "";

void enqueueEvent(const String& line) {
  if (queueCount >= MAX_QUEUE) {
    // Drop oldest if full to avoid crashing
    queueHead = (queueHead + 1) % MAX_QUEUE;
    queueCount--;
  }
  int tail = (queueHead + queueCount) % MAX_QUEUE;
  eventQueue[tail] = line;
  queueCount++;
}

bool sendEventToServer(const String& rawLine) {
  if (WiFi.softAPgetStationNum() == 0) {
    Serial.println("[QUEUE] No laptop connected to esp32_test yet.");
    return false;
  }

  HTTPClient http;
  http.setTimeout(3000);
  if (!http.begin(SERVER_URL)) {
    Serial.println("[HTTP] Failed to initialize client.");
    return false;
  }

  http.addHeader("Content-Type", "text/plain");
  int httpCode = http.POST(rawLine);
  String response = http.getString();
  http.end();

  if (httpCode == 200 || httpCode == 201) {
    Serial.print("[HTTP OK] Sent: ");
    Serial.print(rawLine);
    Serial.print(" | Server response: ");
    Serial.println(response);
    return true;
  }

  if (httpCode >= 400 && httpCode < 500) {
    // Server rejected malformed/invalid data; do not retry forever
    Serial.print("[HTTP REJECTED ");
    Serial.print(httpCode);
    Serial.print("] ");
    Serial.println(response);
    return true;
  }

  Serial.print("[HTTP FAIL] Code=");
  Serial.print(httpCode);
  Serial.print(" | Will retry: ");
  Serial.println(rawLine);
  return false;
}

void processQueue() {
  if (queueCount == 0) return;

  unsigned long now = millis();
  if (now - lastRetryMs < RETRY_INTERVAL_MS) return;
  lastRetryMs = now;

  String nextLine = eventQueue[queueHead];
  if (sendEventToServer(nextLine)) {
    queueHead = (queueHead + 1) % MAX_QUEUE;
    queueCount--;
  }
}

void handleUartFromSTM32() {
  while (Serial2.available() > 0) {
    char ch = (char)Serial2.read();

    if (ch == '\r') {
      continue;
    }

    if (ch == '\n') {
      uartBuffer.trim();
      if (uartBuffer.length() > 0) {
        Serial.print("[STM32 RX] ");
        Serial.println(uartBuffer);

        if (!sendEventToServer(uartBuffer)) {
          enqueueEvent(uartBuffer);
        }
      }
      uartBuffer = "";
    } else {
      if (uartBuffer.length() < 120) {
        uartBuffer += ch;
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(STM32_BAUD, SERIAL_8N1, STM32_RX_PIN, STM32_TX_PIN);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  Serial.println();
  Serial.println("============================================");
  Serial.println("ESP32 RFID Attendance Forwarder Started");
  Serial.print("Wi-Fi AP SSID : ");
  Serial.println(AP_SSID);
  Serial.print("ESP32 AP IP   : ");
  Serial.println(WiFi.softAPIP());
  Serial.print("Target Server : ");
  Serial.println(SERVER_URL);
  Serial.println("============================================");

  server.on("/", []() {
    String html = "<h1>RFID ATTENDANCE - ESP32 AP ONLINE</h1>";
    html += "<p>ESP32 IP: " + WiFi.softAPIP().toString() + "</p>";
    html += "<p>Connected Stations: " + String(WiFi.softAPgetStationNum()) + "</p>";
    html += "<p>Pending Queue: " + String(queueCount) + "</p>";
    html += "<p>Forwarding Events To: " + String(SERVER_URL) + "</p>";
    server.send(200, "text/html", html);
  });

  server.begin();
}

void loop() {
  server.handleClient();
  handleUartFromSTM32();
  processQueue();
}
