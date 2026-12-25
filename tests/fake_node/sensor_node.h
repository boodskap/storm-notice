// Stands in for the shared sensor_node.h: settings, a battery, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

extern uint16_t fakeBatteryMv;
extern sensorlink::Items<sensorlink::kMaxSettings> fakeSettings;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline int32_t setting(uint8_t code) {
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) if (i.code == code) return fakeSettings.get(code, i.value);
  return 0;
}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
