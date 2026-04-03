/*
  EMG Muscle Sensor → ESP32 → HTTP Server
  ----------------------------------------
  Reads a generic muscle sensor v3 on GPIO 34,
  smooths the signal, classifies contraction (1) or rest (0),
  and serves the state via HTTP on port 80.

  Endpoint:  GET http://<ESP32_IP>/state
  Response:  plain text "0" or "1"
*/

#include <WiFi.h>
#include <WebServer.h>

// ──────────────── CONFIGURATION ────────────────

// Wi-Fi credentials (update before uploading)
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// EMG sensor pin
const int EMG_PIN = 34;

// Smoothing: number of samples in moving average
const int WINDOW_SIZE = 10;

// Contraction threshold (tune via Serial Monitor)
// Start with 300, adjust based on your sensor readings
int THRESHOLD = 300;

// ──────────────── GLOBALS ────────────────

int readings[WINDOW_SIZE];
int readIndex = 0;
long total = 0;
int smoothed = 0;

int baseline = 0;
int contractionState = 0;

// Throttle serial prints (every 500ms instead of every 20ms)
unsigned long lastPrintTime = 0;
const unsigned long PRINT_INTERVAL = 500;

WebServer server(80);

// ──────────────── BASELINE CALIBRATION ────────────────

void calibrateBaseline() {
  Serial.println("Calibrating baseline... keep muscle relaxed.");
  long sum = 0;
  const int samples = 100;

  for (int i = 0; i < samples; i++) {
    sum += analogRead(EMG_PIN);
    delay(10);
  }

  baseline = sum / samples;
  Serial.print("Baseline set to: ");
  Serial.println(baseline);
}

// ──────────────── SMOOTHING ────────────────

int updateSmoothed(int newVal) {
  total -= readings[readIndex];
  readings[readIndex] = newVal;
  total += newVal;
  readIndex = (readIndex + 1) % WINDOW_SIZE;
  return total / WINDOW_SIZE;
}

// ──────────────── HTTP HANDLER ────────────────

void handleState() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "text/plain", String(contractionState));
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ──────────────── SETUP ────────────────

void setup() {
  Serial.begin(9600);

  // Init smoothing buffer
  for (int i = 0; i < WINDOW_SIZE; i++) {
    readings[i] = 0;
  }

  // Connect to Wi-Fi with timeout
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting to WiFi");

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWiFi connection failed! Check credentials and restart.");
    while (true) { delay(1000); }
  }

  Serial.println();
  Serial.print("Connected! IP: ");
  Serial.println(WiFi.localIP());

  // Calibrate resting baseline
  calibrateBaseline();

  // Start HTTP server
  server.on("/state", handleState);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started on port 80");
}

// ──────────────── LOOP ────────────────

void loop() {
  // Reconnect Wi-Fi if dropped
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost, reconnecting...");
    WiFi.reconnect();
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
      delay(500);
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("Reconnected! IP: ");
      Serial.println(WiFi.localIP());
    }
  }

  // Handle incoming HTTP requests
  server.handleClient();

  // Read and smooth EMG signal
  int raw = analogRead(EMG_PIN);
  smoothed = updateSmoothed(raw);

  // Classify: subtract baseline, compare to threshold
  int active = smoothed - baseline;
  if (active < 0) active = 0;
  contractionState = (active > THRESHOLD) ? 1 : 0;

  // Debug output — throttled to avoid flooding serial at 9600 baud
  unsigned long now = millis();
  if (now - lastPrintTime >= PRINT_INTERVAL) {
    lastPrintTime = now;
    Serial.print("Raw: ");
    Serial.print(raw);
    Serial.print(" | Smoothed: ");
    Serial.print(smoothed);
    Serial.print(" | Active: ");
    Serial.print(active);
    Serial.print(" | State: ");
    Serial.println(contractionState);
  }

  delay(20); // ~50 Hz sampling rate
}
