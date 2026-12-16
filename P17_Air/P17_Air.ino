#include "Mono.h"
#include "Pms5003.h"

// 仅在有参照仪和成对测量记录时修改这两项，只影响 PM2.5。
constexpr float GAIN = 1.0f;
constexpr float OFFSET = 0.0f;
constexpr uint16_t ALERT_UG = 75;  // 演示提醒值，不是空气质量标准
constexpr uint32_t WARMUP_MS = 30000;
constexpr uint32_t TIMEOUT_MS = 7000;

Mono oled;
Pms5003 sensor;
bool live = false, warming = true;
uint32_t firstFrame = 0, lastFrame = 0, lastReport = 0;

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  if (!oled.begin(0x3C)) Serial.println("OLED unavailable. Serial output only.");
  Serial.println("PMS5003 active mode, 9600 8N1, RX=GPIO16. Unit: ug/m3");
}

void reportAir(uint32_t now) {
  char line[36];
  oled.clear();
  oled.text(0, 1, "PMS5003       UG/M3");
  oled.box(0, 11, 128, 1);
  if (!live || sensor.fault || warming) {
    if (!live) snprintf(line, sizeof(line), "NO DATA");
    else if (sensor.fault) snprintf(line, sizeof(line), "FAULT %u", sensor.fault);
    else snprintf(line, sizeof(line), "WARM %lus",
                  (unsigned long)((WARMUP_MS - (now - firstFrame) + 999) / 1000));
    oled.text(0, 21, line, 2);
    Serial.printf("%s, rejected=%lu\n", line, (unsigned long)sensor.rejected);
    snprintf(line, sizeof(line), "BAD SUM %lu", (unsigned long)sensor.rejected);
    oled.text(0, 50, line);
  } else {
    long pm25 = constrain(lroundf(GAIN * sensor.pm25 + OFFSET), 0L, 65535L);
    oled.text(0, 16, "PM2.5");
    oled.text(71, 16, pm25 >= ALERT_UG ? "HIGH!" : "READING");
    snprintf(line, sizeof(line), "%ld", pm25);
    oled.text(0, 27, line, 3);
    snprintf(line, sizeof(line), "1:%u 10:%u", sensor.pm1, sensor.pm10);
    oled.text(0, 55, line);
    Serial.printf("PM1=%u PM2.5=%ld (raw %u) PM10=%u ug/m3 %s, age=%lu ms, rejected=%lu\n",
                  sensor.pm1, pm25, sensor.pm25, sensor.pm10, pm25 >= ALERT_UG ? "HIGH" : "",
                  (unsigned long)(now - lastFrame), (unsigned long)sensor.rejected);
  }
  oled.flush();
}

void loop() {
  uint32_t now = millis();
  if (live && now - lastFrame >= TIMEOUT_MS) live = false;
  while (Serial2.available()) {
    uint8_t previousFault = sensor.fault;
    if (!sensor.accept(Serial2.read())) continue;
    if (!live || previousFault || sensor.fault) {
      firstFrame = now;
      warming = true;
    }
    lastFrame = now;
    live = true;
  }
  if (warming && live && now - firstFrame >= WARMUP_MS) warming = false;
  if (now - lastReport >= 1000) {
    lastReport = now;
    reportAir(now);
  }
  delay(2);
}
