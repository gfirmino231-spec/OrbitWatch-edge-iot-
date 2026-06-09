/*
 * ============================================================
 * OrbitWatch — Nó Sensor de Campo (ESP32)
 * Global Solution FIAP — Edge Computing & Computer Systems
 * Integrante: Gustavo Firmino Barbosa — RM: 566903 — ESP1
 * ============================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

// ─── CONFIGURAÇÕES DE REDE ────────────────────────────────────
#define WIFI_SSID     "Wokwi-GUEST"
#define WIFI_PASSWORD ""

#define MQTT_BROKER   "broker.hivemq.com"
#define MQTT_PORT     1883
#define MQTT_CLIENT_ID "orbitwatch_node_001"

// Tópicos MQTT
#define TOPIC_SENSOR  "orbitwatch/sensor/001/data"
#define TOPIC_ALERT   "orbitwatch/alert/001"

// ─── PINOS ───────────────────────────────────────────────────
#define PIN_DHT        4
#define PIN_MQ2       34
#define PIN_RAIN      35
#define PIN_LED_GREEN 25
#define PIN_LED_RED   26
#define PIN_BUZZER    27

// ─── DISPLAY OLED ────────────────────────────────────────────
#define OLED_WIDTH  128
#define OLED_HEIGHT  64
#define OLED_ADDR   0x3C

#define DHT_TYPE DHT22

#define THRESHOLD_TEMP_FIRE   45.0
#define THRESHOLD_SMOKE      2500
#define THRESHOLD_RAIN_LOW    500

#define SEND_INTERVAL_MS  10000

DHT dht(PIN_DHT, DHT_TYPE);
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

WiFiClient espClient;
PubSubClient mqtt(espClient);

unsigned long lastSendTime = 0;
bool alertActive = false;
String lastAlertMsg = "";

void connectWiFi();
void connectMQTT();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void readAndPublish();
void triggerLocalAlert(bool activate, String msg = "");
void updateDisplay(float temp, float hum, int smoke, int rain, String status);
void beep(int times, int durationMs);

void setup() {
  Serial.begin(115200);
  Serial.println("\n[OrbitWatch] Iniciando nó sensor...");

  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED,   OUTPUT);
  pinMode(PIN_BUZZER,    OUTPUT);
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_RED,   LOW);

  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[OLED] Falha ao iniciar display!");
  } else {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("OrbitWatch v1.0");
    display.println("Inicializando...");
    display.display();
  }

  dht.begin();

  connectWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
  connectMQTT();

  digitalWrite(PIN_LED_GREEN, HIGH);
  beep(2, 100);
  Serial.println("[OrbitWatch] Pronto.");
}

void loop() {
  if (!mqtt.connected()) {
    connectMQTT();
  }
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastSendTime >= SEND_INTERVAL_MS) {
    lastSendTime = now;
    readAndPublish();
  }
}

void connectWiFi() {
  Serial.print("[WiFi] Conectando ao simulador...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 15) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Conectado com sucesso!");
  } else {
    Serial.println("\n[WiFi] Falha de timeout no Wokwi.");
  }
}

void connectMQTT() {
  int attempts = 0;
  while (!mqtt.connected() && attempts < 3) {
    Serial.print("[MQTT] Conectando ao broker público HiveMQ...");
    if (mqtt.connect(MQTT_CLIENT_ID)) {
      Serial.println(" OK! CONECTADO.");
      mqtt.subscribe(TOPIC_ALERT);
      Serial.println("[MQTT] Inscrito no tópico de alertas.");
    } else {
      Serial.print(" Falhou, rc=");
      Serial.println(mqtt.state());
      delay(2000);
    }
    attempts++;
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println("[MQTT] Alerta recebido em " + String(topic) + ": " + message);

  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, message);

  if (!err) {
    String level = doc["level"] | "LOW";
    String type  = doc["type"]  | "";
    String msg   = doc["msg"]   | "Alerta recebido";

    if (level == "HIGH" || level == "CRITICAL") {
      triggerLocalAlert(true, type + ": " + msg);
    } else {
      triggerLocalAlert(false);
    }
  }
}

void readAndPublish() {
  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();
  int   smokeRaw    = analogRead(PIN_MQ2);
  int   rainRaw     = analogRead(PIN_RAIN);

  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("[SENSOR] Falha na leitura do DHT22!");
    temperature = -1;
    humidity    = -1;
  }

  int riskScore = 0;
  if (temperature > THRESHOLD_TEMP_FIRE) riskScore += 40;
  if (smokeRaw > THRESHOLD_SMOKE)        riskScore += 40;
  if (rainRaw < THRESHOLD_RAIN_LOW)      riskScore += 20;

  String statusLocal = (riskScore >= 60) ? "RISCO_ALTO"
                     : (riskScore >= 30) ? "RISCO_MEDIO"
                     : "NORMAL";

  StaticJsonDocument<256> doc;
  doc["node_id"]    = MQTT_CLIENT_ID;
  doc["temp_c"]     = temperature;
  doc["humidity"]   = humidity;
  doc["smoke_adc"]  = smokeRaw;
  doc["rain_adc"]   = rainRaw;
  doc["risk_score"] = riskScore;
  doc["status"]     = statusLocal;

  char jsonBuffer[256];
  serializeJson(doc, jsonBuffer);

  bool published = mqtt.publish(TOPIC_SENSOR, jsonBuffer);
  Serial.print("[MQTT] Publicando dados: ");
  Serial.println(published ? "SUCESSO" : "FALHOU");
  Serial.println(jsonBuffer);

  if (riskScore >= 60 && !alertActive) {
    triggerLocalAlert(true, statusLocal);
  } else if (riskScore < 30 && alertActive) {
    triggerLocalAlert(false);
  }

  String displayStatus = alertActive ? "!! " + lastAlertMsg : statusLocal;
  updateDisplay(temperature, humidity, smokeRaw, rainRaw, displayStatus);
}

void triggerLocalAlert(bool activate, String msg) {
  alertActive  = activate;
  lastAlertMsg = msg;

  if (activate) {
    Serial.println("[ALERTA LOCAL ATIVADO]: " + msg);
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_RED,   HIGH);
    beep(3, 200);
  } else {
    Serial.println("[ALERTA LOCAL DESATIVADO]");
    digitalWrite(PIN_LED_RED,   LOW);
    digitalWrite(PIN_LED_GREEN, HIGH);
    noTone(PIN_BUZZER);
  }
}

void updateDisplay(float temp, float hum, int smoke, int rain, String status) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("=== OrbitWatch ===");

  display.setCursor(0, 12);
  display.print("Temp: ");
  display.print(temp, 1);
  display.println(" C");

  display.setCursor(0, 22);
  display.print("Umid: ");
  display.print(hum, 1);
  display.println(" %");

  display.setCursor(0, 32);
  display.print("Fumaca ADC: ");
  display.println(smoke);

  display.setCursor(0, 42);
  display.print("Chuva ADC:  ");
  display.println(rain);

  display.setCursor(0, 54);
  display.println(status.substring(0, 21));

  display.display();
}

void beep(int times, int durationMs) {
  for (int i = 0; i < times; i++) {
    tone(PIN_BUZZER, 1000);
    delay(durationMs);
    noTone(PIN_BUZZER);
    delay(100);
  }
}
