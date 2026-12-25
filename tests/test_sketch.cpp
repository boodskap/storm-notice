// Runs the sketch itself against a pretend AS3935, down to the bits on the I2C wires.
// Runs on a computer: tests/run.sh
#include <cstdio>

#include "storm_notice.ino"

FakePower fakePower;
uint16_t fakeBatteryMv = 4000;
sensorlink::Items<sensorlink::kMaxSettings> fakeSettings;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// ---------- The pretend chip ----------

static uint32_t now = 0;
static void (*onEdge)() = nullptr;
static double edgePart = 0;

struct FakeChip {
  bool there = true, irqWire = true, calibrates = true;
  uint8_t reg[0x40] = {};
  double hzAtZero = 520000;  // with none of its own capacitors
  bool irq = false;
  int calibrations = 0, badOrder = 0;

  FakeChip() { reset(); }
  void reset() {
    memset(reg, 0, sizeof(reg));
    reg[0] = 0x24; reg[1] = 0x22; reg[2] = 0xC2;
    irq = false;
  }
  bool asleep() const { return reg[0] & 1; }
  double hz() const { return hzAtZero / sqrt(1 + (reg[8] & 0x0F) * 8.0 / 960.0); }
  void event(uint8_t what, uint8_t km = 0xFF) {
    if (asleep()) return;
    reg[3] = (reg[3] & 0xF0) | what;
    if (km != 0xFF) reg[7] = km;
    irq = true;
  }
  void written(uint8_t r, uint8_t v) {
    if (r == 0x3C && v == 0x96) return reset();
    if (r == 0x3D && v == 0x96) {
      // It needs its antenna for this, so the antenna has to be tuned and the receiver on
      if (asleep()) badOrder++;
      calibrations++;
      reg[0x3A] = reg[0x3B] = calibrates ? 0x80 : 0x40;
      return;
    }
    if (r == 0 && (v & 1)) reg[0x3A] = reg[0x3B] = 0;
    if (r < 9) reg[r] = v;
  }
  uint8_t readOut(uint8_t r) {
    const uint8_t v = r < 0x40 ? reg[r] : 0;
    if (r == 3) { irq = false; reg[3] &= 0xF0; }
    return v;
  }

  // I2C slave
  bool pullsData = false, listening = false, sending = false;
  int bit = 0, byteNumber = 0;
  uint8_t shift = 0, pointer = 0, out = 0;
  void startCondition() { bit = -1; byteNumber = 0; shift = 0; sending = false; pullsData = false; listening = there; }
  void stopCondition() { listening = false; pullsData = false; }
  void clockRises(bool data) {
    if (!listening || bit >= 8 || sending) return;
    shift = shift << 1 | data;
  }
  void clockFalls() {
    if (!listening) return;
    bit++;
    if (sending) {
      if (bit < 8) pullsData = !(out >> (7 - bit) & 1);
      else if (bit == 8) pullsData = false;  // the master says whether it wants more: never here
      else listening = false;
      return;
    }
    if (bit == 8) {
      if (byteNumber == 0) {
        if (shift >> 1 != 0x03) { listening = false; return; }
      } else if (byteNumber == 1) pointer = shift;
      else written(pointer++, shift);
      pullsData = true;  // acknowledge
    } else if (bit == 9) {
      pullsData = false;
      bit = 0;
      if (byteNumber == 0 && (shift & 1)) {
        sending = true;
        out = readOut(pointer++);
        pullsData = !(out >> 7 & 1);
      }
      byteNumber++;
      shift = 0;
    }
  }
};
static FakeChip fake;

// ---------- The wires ----------

static uint8_t modes[32], outputs[32];
static bool drivenLow(uint8_t pin) { return modes[pin] == OUTPUT && outputs[pin] == LOW; }
static bool sclNow() { return !drivenLow(D0); }
static bool sdaNow() { return !drivenLow(D6) && !fake.pullsData; }
static bool scl = true, sda = true;
static void wiresMoved() {
  const bool c = sclNow(), d = sdaNow();
  if (c && scl && d != sda) { if (d) fake.stopCondition(); else fake.startCondition(); }
  if (c && !scl) fake.clockRises(d);
  if (!c && scl) fake.clockFalls();
  scl = c;
  sda = sdaNow();
}
void pinMode(uint8_t pin, uint8_t mode) {
  // Nobody may push against the chip on these wires
  if (mode == OUTPUT && (pin == D0 || pin == D6)) CHECK(outputs[pin] == LOW);
  if (pin == D7) CHECK(mode != OUTPUT);
  modes[pin] = mode;
  wiresMoved();
}
void digitalWrite(uint8_t pin, uint8_t level) { outputs[pin] = level; wiresMoved(); }
int digitalRead(uint8_t pin) {
  if (pin == D7) return fake.there && fake.irqWire && fake.irq ? HIGH : LOW;
  return (pin == D0 ? sclNow() : sdaNow()) ? HIGH : LOW;
}
void attachInterrupt(uint8_t, void (*call)(), int) { onEdge = call; edgePart = 0; }
void detachInterrupt(uint8_t) { onEdge = nullptr; }
uint32_t millis() { return now; }
void delay(uint32_t ms) {
  now += ms;
  if (!onEdge || !fake.there || !fake.irqWire || !(fake.reg[8] & 0x80)) return;
  edgePart += ms / 1000.0 * fake.hz() / (16 << (fake.reg[3] >> 6));
  for (; edgePart >= 1; edgePart -= 1) onEdge();
}

// ---------- The sensor's life, as in sensor_node.h ----------

static bool receiverThere = true, radioDisturbs = true;
static int early = 0;
static uint32_t lastRoundAt = 0;
static sensorlink::Report last;
static void round() {
  last = sensorlink::Report();
  measure(last, 25);
  if (radioDisturbs) fake.event(0x08, 1);  // our own radio, very near and strong
  delay(1500);
  reported(receiverThere);
  lastRoundAt = millis();
}
static void sleepMs(uint32_t ms) {
  const uint32_t start = millis();
  while (millis() - start < ms) {
    if (reportNow() && millis() - lastRoundAt >= 5000) { early++; round(); }
    delay(SLEEP_STEP_MS);
  }
}
static void strike(uint8_t km) { fake.event(0x08, km); sleepMs(2000); }
static int32_t said(uint8_t code) { return last.values.get(code, -1); }
using namespace sensorlink;

int main() {
  // Start: tunes, calibrates, listens
  setup();
  round();
  CHECK(fakePower.DCDCEN == 0);
  CHECK(chip.running());
  CHECK(chip.antennaHz() > 496000 && chip.antennaHz() < 504000);
  CHECK(fake.reg[1] == 0x22 && (fake.reg[2] & 0x3F) == 0x02 && fake.reg[3] == 0);
  CHECK(said(kAlarm) == 0 && said(kSensorFault) == 0 && said(kCount) == 0 && said(kLightningDistance) == -1);
  CHECK(last.values.list[0].code == kAlarm);
  CHECK(fake.asleep());  // while the radio runs
  sleepMs(3600000);
  CHECK(early == 0 && !fake.asleep() && fake.badOrder == 0);
  round();
  CHECK(said(kCount) == 0);  // our own radio was not taken for lightning

  // One or two events are not a storm, but they are counted
  sleepMs(60000);
  early = 0;
  strike(1);
  strike(12);
  sleepMs(3600000 / 2);
  CHECK(early == 0);
  round();
  CHECK(said(kAlarm) == 0 && said(kCount) == 2 && said(kLightningDistance) == -1);
  sleepMs(3600000);

  // A far storm: no warning, but it is told, and then every ten minutes when it changed
  early = 0;
  for (int i = 0; i < 3; i++) strike(37);
  sleepMs(5000);
  CHECK(early == 1 && said(kAlarm) == 0 && said(kCount) == 3);
  strike(37);
  sleepMs(700000);
  CHECK(early == 2 && said(kAlarm) == 0 && said(kLightningDistance) == 37 && said(kCount) == 4);
  // It comes near: told at once
  strike(20);
  CHECK(early == 3 && said(kAlarm) == 1 && said(kLightningDistance) == 20 && said(kCount) == 5);
  // Overhead is 0 km, told within ten minutes, not with every strike
  for (int i = 0; i < 200; i++) strike(1);
  CHECK(early <= 4);
  sleepMs(600000);
  CHECK(said(kAlarm) == 1 && said(kLightningDistance) == 0 && said(kCount) >= 200 && said(kCount) <= 205);  // it misses one while the radio runs
  // It moves away and is over half an hour after the last near strike
  early = 0;
  fake.event(0x00, 63);
  sleepMs(15 * 60000);
  CHECK(said(kAlarm) == 1 && said(kLightningDistance) == -1);
  sleepMs(10 * 60000);
  CHECK(said(kAlarm) == 0);
  sleepMs(3600000);
  round();
  CHECK(said(kAlarm) == 0 && said(kCount) == 0 && said(kLightningDistance) == -1);
  sleepMs(10000);

  // A storm while the receiver is off is told when it is back
  receiverThere = false;
  for (int i = 0; i < 3; i++) strike(8);
  sleepMs(20000);
  receiverThere = true;
  sleepMs(20000);
  CHECK(said(kAlarm) == 1 && said(kLightningDistance) == 8);
  sleepMs(2 * 3600000);

  // The settings
  fakeSettings.add(kThreshold, 5);
  fakeSettings.add(kSensitivity, 4);
  fakeSettings.add(kHoldMin, 1);
  round();
  CHECK(fake.reg[1] == 0x26 && (fake.reg[2] & 0x3F) == 0x06);
  sleepMs(10000);
  for (int i = 0; i < 3; i++) strike(8);
  sleepMs(5000);
  CHECK(!sky.warn() && sky.storm());
  strike(5);
  CHECK(said(kAlarm) == 1);
  sleepMs(70000);
  CHECK(said(kAlarm) == 0 && !sky.storm());
  fakeSettings = Items<kMaxSettings>();
  round();
  sleepMs(2 * 3600000);

  // Disturbances are never a storm. Many of them make it deaf, and it says so
  early = 0;
  for (int i = 0; i < 20; i++) { fake.event(0x04); sleepMs(60000); }
  CHECK(early == 0 && said(kSensorFault) == 0);
  for (int i = 0; i < 700; i++) { fake.event(0x04); sleepMs(2000); }
  CHECK(said(kSensorFault) == 1);
  CHECK(said(kAlarm) == -1 && said(kCount) == -1);  // it cannot say that all is quiet
  sleepMs(25 * 60000);
  CHECK(said(kSensorFault) == 0 && said(kAlarm) == 0);

  // Steady noise: it adapts, and goes back when the noise is gone
  fake.event(0x01);
  sleepMs(2000);
  CHECK(chip.noiseLevel() == 3 && fake.reg[1] == 0x32);
  sleepMs(3700000);
  CHECK(chip.noiseLevel() == 2);
  // Too much of it: it says that it cannot hear, and recovers
  for (int i = 0; i < 1500; i++) { fake.event(0x01); sleepMs(1000); }
  CHECK(chip.noiseLevel() == 7 && said(kSensorFault) == 1);
  sleepMs(6 * 3600000);
  CHECK(said(kSensorFault) == 0 && chip.noiseLevel() == 2);

  // The chip forgot its settings, as after a dip in its power: set up again with the next report
  fake.reset();
  round();
  CHECK(chip.running() && said(kSensorFault) == 0 && (fake.reg[8] & 0x0F) != 0);
  sleepMs(60000);

  // A broken wire to IRQ, a missing chip, a failed calibration: found with the next report
  fake.irqWire = false;
  round();
  CHECK(said(kSensorFault) == 1 && said(kAlarm) == -1);
  fake.irqWire = true;
  sleepMs(60000);
  round();
  CHECK(said(kSensorFault) == 0);
  sleepMs(60000);
  fake.there = false;
  round();
  CHECK(said(kSensorFault) == 1);
  fake.there = true;
  fake.reset();
  sleepMs(60000);
  round();
  CHECK(said(kSensorFault) == 0);
  fake.calibrates = false;
  early = 0;
  sleepMs(10000);  // it fails when it wakes after the radio, and is told at once
  CHECK(early == 1 && said(kSensorFault) == 1);
  fake.calibrates = true;
  // An antenna that cannot be tuned, such as one next to metal
  fake.reset();
  fake.hzAtZero = 450000;
  round();
  CHECK(said(kSensorFault) == 1);
  fake.hzAtZero = 520000;
  round();
  CHECK(said(kSensorFault) == 0);

  // An empty battery sends nothing
  sleepMs(3700000);
  early = 0;
  fakeBatteryMv = 3200;
  for (int i = 0; i < 3; i++) strike(5);
  CHECK(early == 0);
  fakeBatteryMv = 4000;
  sleepMs(3000);
  CHECK(early == 1 && said(kAlarm) == 1);

  // The board's clock jumps back every seven weeks: the warning neither ends nor hangs
  now = 0;
  lastRoundAt = 0;
  sleepMs(20 * 60000);
  CHECK(sky.warn());
  sleepMs(12 * 60000);
  CHECK(!sky.warn());

  std::printf(failures ? "%d checks failed\n" : "All storm notice checks passed\n", failures);
  return failures != 0;
}
