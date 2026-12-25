// Storm notice: Seeed XIAO nRF52840 + Wio-SX1262 + an AS3935 lightning sensor. It tells the home
// receiver or a LoRaWAN gateway when it hears lightning near. It is a convenience: it misses
// lightning and can be fooled, so it must never decide whether it is safe to be outside.
// The chip is driven in as3935.h, and storm_logic.h decides what counts as a storm. Sleeping,
// radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "sensor_node.h"

#include "as3935.h"
#include "storm_logic.h"

// D0 is the clock, because that wire rests high. D0's pin must be cut all the same: see the README.
As3935 chip(D0, D6, D7);
storm::StormLogic sky;

struct Told {
  bool warn = false, fault = false;
  uint16_t count = 0;
  uint8_t km = 0;
};
Told told, onItsWay;
uint32_t lookedAt = 0, sentAt = 0, quietMs = 0;
bool everTold = false, resting = false;

storm::Rules rules() {
  const int32_t km = setting(sensorlink::kThreshold);
  storm::Rules r;
  r.warnKm = km < 1 ? 1 : km > 40 ? 40 : km;
  r.holdMinutes = setting(sensorlink::kHoldMin);
  r.eventsToTrust = EVENTS_TO_TRUST;
  return r;
}

bool fault() { return !chip.running() || sky.deaf(); }

// Lets the time since the last look pass, and returns it.
uint32_t passTime() {
  const uint32_t now = millis();
  uint32_t step = now - lookedAt;
  // The board's clock jumps back every seven weeks. A real step is never this long.
  if (step > 300000UL) step = 1000;
  lookedAt = now;
  sky.pass(step, rules());
  return step;
}

// Takes up what the chip has heard. Called once a second.
void look() {
  // The radio has gone back to sleep by now.
  if (resting) chip.wake();
  resting = false;
  const uint32_t step = passTime();
  uint8_t km = storm::kOutOfRange;
  quietMs += step;
  switch (chip.listen(km)) {
    case As3935::kLightning:
      sky.lightning(km, rules());
      break;
    case As3935::kNewDistance:
      sky.distance(km, rules());
      break;
    case As3935::kDisturbance:
      sky.couldNotHear(1500);  // the chip shuts its ears for 1.5 s then
      break;
    case As3935::kNoise:
      // Steady noise from something near. Try to live with it. At the end of the scale it is deaf.
      quietMs = 0;
      if (!chip.allowNoise(true)) sky.couldNotHear(step);
      break;
    case As3935::kNothing:
      break;
  }
  if (quietMs >= 3600000UL) {
    quietMs = 0;
    chip.allowNoise(false);
  }
}

void prepareSensor() {
  // No switching voltage converter in the processor: its coil would disturb the sensor.
  NRF_POWER->DCDCEN = 0;
  chip.begin();
  delay(100);
}

// sensor_node.h asks this every SLEEP_STEP_MS while the sensor sleeps.
bool reportNow() {
  look();
  bool news = !everTold || sky.warn() != told.warn || fault() != told.fault;
  // While a storm is about, tell where it is now and then.
  if (!news && sky.storm() && millis() - sentAt >= STORM_REPORT_MS) {
    uint8_t km = storm::kOutOfRange;
    sky.distanceKm(km);
    news = km != told.km || sky.heardIn(60) != told.count;
  }
  return news && readBatteryMv() >= BATTERY_STOP_MV;
}

void measure(sensorlink::Report& report, float) {
  chip.setSensitivity(setting(sensorlink::kSensitivity));
  look();
  if (!chip.selfTest()) chip.start(setting(sensorlink::kSensitivity));
  passTime();
#if TRIAL == 2
  // Three strikes at 8 km that never were, once after each start, to try the way to your phone.
  static bool pretended = false;
  for (int i = 0; i < EVENTS_TO_TRUST && !pretended; i++) sky.lightning(8, rules());
  pretended = true;
#endif

  uint8_t km = storm::kOutOfRange;
  const bool known = sky.distanceKm(km);
  // "No warning" must not be said by a sensor that cannot hear. A warning may still stand.
  if (!fault() || sky.warn()) {
    report.values.add(sensorlink::kAlarm, sky.warn());
    if (known) report.values.add(sensorlink::kLightningDistance, km);
    report.values.add(sensorlink::kCount, sky.heardIn(60));
  }
  report.values.add(sensorlink::kSensorFault, fault());

  onItsWay.warn = sky.warn();
  onItsWay.fault = fault();
  onItsWay.count = sky.heardIn(60);
  onItsWay.km = km;
  // Our own radio starts now. It must not be taken for lightning.
  chip.rest();
  resting = true;
}

void reported(bool delivered) {
  sentAt = millis();
  if (!delivered) return;
  told = onItsWay;
  everTold = true;
}

#if TRIAL == 1
// Prints what the chip hears, to try it at the table and to find a quiet place for it.
void setup() {
  prepareSensor();
  Serial.begin(115200);
}
void loop() {
  while (!Serial) delay(100);
  if (!chip.running()) {
    const bool good = chip.start(8);
    Serial.printf("%s. Antenna at %lu Hz, wanted 482500 to 517500\n", good ? "Listening" : "FAULT", static_cast<unsigned long>(chip.antennaHz()));
    if (!good) delay(3000);
  }
  uint8_t km = 0;
  const As3935::Event event = chip.listen(km);
  if (event == As3935::kNoise) Serial.println(chip.allowNoise(true) ? "Steady noise" : "Steady noise, too loud to hear anything");
  if (event == As3935::kDisturbance) Serial.println("A disturbance from something electric");
  if (event == As3935::kLightning) Serial.printf("Taken for lightning, front of the storm at %u km (1: overhead, 63: too far)\n", km);
  delay(20);
}
#else
void setup() { beginNode(); }
void loop() { runNode(); }
#endif
