#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
// Nếu bạn dùng ngrok HTTPS, sẽ cần WiFiClientSecure. Hiện dùng Flask HTTP cục bộ nên không bắt buộc.
// #include <WiFiClientSecure.h>

#include "DHT.h"
#include <ESP32Servo.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ==== Pin mapping khớp với diagram.json ====
#define DHTPIN      4           // DHT22 -> GPIO4
#define DHTTYPE     DHT22
#define SERVOPIN    5           // Servo PWM -> GPIO5
#define LEDPIN      2           // LED (qua resistor) -> GPIO2
#define BTNPIN      15          // Button -> GPIO15 (sử dụng INPUT_PULLUP)

DHT dht(DHTPIN, DHTTYPE);
Servo fan;

// ==== OLED SSD1306 (I2C: SDA=21, SCL=22, địa chỉ 0x3C) ====
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR     0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ==== Wi-Fi (Wokwi) ====
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// ==== Flask server (qua Private IoT Gateway) ====
const char* SERVER_BASE = "http://host.wokwi.internal:5000";
const char* URL_SENSOR  = "http://host.wokwi.internal:5000/api/sensor";
const char* URL_STATUS  = "http://host.wokwi.internal:5000/api/status";
// Nếu không dùng Gateway mà test nhanh, bạn có thể tạm dùng: "https://httpbin.org/post"

// ==== Thời gian & chế độ ====
unsigned long lastSendMs   = 0;
unsigned long lastOledMs   = 0;
unsigned long lastBtnMs    = 0;
const unsigned long SEND_INTERVAL_MS = 3000;
const unsigned long OLED_INTERVAL_MS = 500;

bool modeAuto = true;       // true: tự động, false: thủ công
float targetTemp = 25.0f;   // mục tiêu ban đầu (có thể lấy từ /api/status)
int   manualFanDeg = 90;    // góc quạt khi ở chế độ thủ công

// ==== Trạng thái đo ====
float currTemp = NAN;
float currHum  = NAN;
int   currFanDeg = 0;

// ==== Hàm phụ ====
void connectWiFi() {
  WiFi.mode(WIFI_STA);
  // Wokwi khuyến nghị dùng kênh 6 để kết nối nhanh
  WiFi.begin(ssid, password, 6);
  Serial.print("Kết nối WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(100); Serial.print("."); }
  Serial.println("\n✅ WiFi OK");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
}

void initOLED() {
  Wire.begin(21, 22); // SDA=21, SCL=22
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("❌ OLED không khởi tạo được!");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("Smart AC Sensor"));
    display.display();
  }
}

void updateOLED() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.print("Mode: "); display.println(modeAuto ? "Auto" : "Manual");
  display.print("Target: "); display.print(targetTemp, 1); display.println(" C");

  display.print("Temp : "); display.print(currTemp, 2); display.println(" C");
  display.print("Hum  : "); display.print(currHum, 1);  display.println(" %");

  display.print("Fan  : "); display.print(currFanDeg);  display.println(" deg");

  display.display();
}

void applyControl() {
  if (modeAuto && !isnan(currTemp)) {
    // Điều khiển dựa theo targetTemp
    // Ví dụ: khi temp > targetTemp + 0.5, map khoảng (target->target+10) -> (30->180)
    float delta = currTemp - targetTemp;
    if (delta <= 0.5f) {
      currFanDeg = 0;
    } else {
      int deg = map((int)min(max(currTemp, targetTemp), targetTemp + 10), (int)targetTemp, (int)targetTemp + 10, 30, 180);
      currFanDeg = constrain(deg, 0, 180);
    }
  } else {
    // Thủ công: giữ góc theo manualFanDeg
    currFanDeg = constrain(manualFanDeg, 0, 180);
  }

  // Servo và LED
  fan.write(currFanDeg);
  digitalWrite(LEDPIN, (currFanDeg > 0) ? HIGH : LOW);
}

void postSensor() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("⚠️ Mất WiFi, thử kết nối lại...");
    connectWiFi();
  }

  HTTPClient http;
  http.begin(URL_SENSOR);
  http.addHeader("Content-Type", "application/json");

  String payload = "{\"temperature\":" + String(currTemp, 2) +
                   ",\"humidity\":"   + String(currHum, 2)   +
                   ",\"fan_speed\":"  + String(currFanDeg)   +
                   ",\"target_temp\":" + String(targetTemp, 1) +
                   "}";

  int code = http.POST(payload);
  Serial.printf("📡 POST %s => %d\n", URL_SENSOR, code);
  if (code > 0) {
    String resp = http.getString();
    Serial.println("📨 Resp: " + resp);
  } else {
    Serial.printf("❌ HTTP error: %s\n", http.errorToString(code).c_str());
  }
  http.end();
}

void pullStatus() {
  HTTPClient http;
  http.begin(URL_STATUS);
  int code = http.GET();
  if (code == 200) {
    String js = http.getString();
    // TODO: bạn có thể parse JSON để lấy target_temp, fan_speed… (dùng ArduinoJson nếu muốn).
    Serial.println("ℹ️ Status: " + js);
    // Demo đơn giản: nếu muốn, có thể cập nhật targetTemp thủ công bằng cách đọc chuỗi
    // nhưng khuyến nghị dùng ArduinoJson để parse chuẩn.
  } else {
    Serial.printf("⚠️ GET /api/status => %d\n", code);
  }
  http.end();
}

void setup() {
  Serial.begin(115200);

  pinMode(LEDPIN, OUTPUT);
  pinMode(BTNPIN, INPUT_PULLUP);

  dht.begin();
  fan.attach(SERVOPIN); // hoặc fan.attach(SERVOPIN, 500, 2400);

  connectWiFi();
  initOLED();

  Serial.print("Flask server: "); Serial.println(SERVER_BASE);
  Serial.println("Nhấn nút (GPIO15) để chuyển Auto/Manual.");
}

void loop() {
  // Đọc cảm biến
  currHum  = dht.readHumidity();
  currTemp = dht.readTemperature();

  if (isnan(currHum) || isnan(currTemp)) {
    Serial.println("❌ Lỗi đọc DHT22");
    delay(1000);
    return;
  }

  // Button: nhấn (mức LOW) để toggle chế độ, có debounce
  unsigned long now = millis();
  if (digitalRead(BTNPIN) == LOW && now - lastBtnMs > 250) {
    modeAuto = !modeAuto;
    lastBtnMs = now;
    Serial.printf("🔀 Mode switched: %s\n", modeAuto ? "Auto" : "Manual");
  }

  // Áp dụng điều khiển quạt + LED
  applyControl();

  // Cập nhật OLED định kỳ
  if (now - lastOledMs >= OLED_INTERVAL_MS) {
    lastOledMs = now;
    updateOLED();
  }

  // Gửi dữ liệu định kỳ và (tuỳ chọn) kéo trạng thái
  if (now - lastSendMs >= SEND_INTERVAL_MS) {
    lastSendMs = now;
    postSensor();
    // (Tuỳ chọn) kéo trạng thái từ server để đồng bộ target/fan
    // pullStatus();
  }
}