#include "resin.h"

Resin resin;
String applicationUUID = "1234567890";
String deviceType = "ESP8266";
String split = "_";
String ssid = "";
String password = "";

unsigned long last_tick_ms = 0;
constexpr unsigned long TICK_INTERVAL_MS = 1000;

void setup()
{
  Serial.begin(115200);
  resin.Setup(deviceType, applicationUUID, split, ssid, password);
}

void loop()
{
  resin.Loop();

  unsigned long now = millis();
  if (now - last_tick_ms >= TICK_INTERVAL_MS)
  {
    last_tick_ms = now;
    // Місце для ваших періодичних завдань раз на секунду без блокування Loop()
  }
}
