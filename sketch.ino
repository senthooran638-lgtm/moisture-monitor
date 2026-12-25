#include <WiFi.h>
#include <PubSubClient.h>
#include <LittleFS.h>
#include <time.h>

const int SENSOR_PIN = 34;
const float MOIST_MAX = 40.0;
const char* TOPIC = "moisture_ngl_7391/data";
const char* QUEUE = "/q.txt";

WiFiClient net;
PubSubClient mqtt(net);
unsigned long lastRead = 0, lastSend = 0, lastTry = 0;
size_t pos = 0;
bool netOn = true;

void setup() {
  Serial.begin(115200);
  if (!LittleFS.begin(true)) Serial.println("FLASH ERROR");
  WiFi.begin("Wokwi-GUEST", "", 6);
  configTime(19800, 0, "pool.ntp.org");   // India time
  mqtt.setServer("broker.hivemq.com", 1883);
}

void save(const char* msg) {
  File f = LittleFS.open(QUEUE, FILE_APPEND);
  if (f && f.size() < 200000) { f.println(msg); Serial.println("SAVED"); }
  else Serial.println("MEMORY FULL / ERROR");
  if (f) f.close();
}

void sendStored() {
  if (!LittleFS.exists(QUEUE)) return;
  File f = LittleFS.open(QUEUE, FILE_READ);
  f.seek(pos);
  String line = f.readStringUntil('\n');
  size_t next = f.position(), size = f.size();
  f.close();
  line.trim();
  if (mqtt.publish(TOPIC, line.c_str())) {
    Serial.println("SENT old: " + line);
    pos = next;
    if (pos >= size) { LittleFS.remove(QUEUE); pos = 0; }
  }
}

void loop() {
  if (Serial.available()) {          // test: f = cut, n = net on
    char k = Serial.read();
    if (k == 'f') { netOn = false; mqtt.disconnect(); Serial.println("NET CUT"); }
    if (k == 'n') { netOn = true; Serial.println("NET ON"); }
  }

  if (netOn && WiFi.status() == WL_CONNECTED && !mqtt.connected()
      && millis() - lastTry > 5000) {
    lastTry = millis();
    String id = "moist_" + String(esp_random());
    if (mqtt.connect(id.c_str())) Serial.println("MQTT connected");
  }
  mqtt.loop();

  if (mqtt.connected() && millis() - lastSend > 300) {
    lastSend = millis();
    sendStored();
  }

  if (millis() - lastRead < 5000) return;
  lastRead = millis();

  char when[24] = "no-time";
  time_t now = time(nullptr);
  if (now > 1700000000) strftime(when, sizeof(when), "%d-%m %H:%M:%S", localtime(&now));

  float v = analogReadMilliVolts(SENSOR_PIN) / 1000.0;
  char msg[80];
  if (v < 0.5 || v > 3.1) snprintf(msg, sizeof(msg), "%s SENSOR FAULT", when);
  else snprintf(msg, sizeof(msg), "%s moisture=%.1f", when,
                constrain((v - 0.6) / 2.4 * MOIST_MAX, 0.0, MOIST_MAX));
  Serial.println(msg);

  if (LittleFS.exists(QUEUE) || !mqtt.connected() || !mqtt.publish(TOPIC, msg))
    save(msg);
}