// Drives an AS3935 "Franklin" lightning chip over I2C. It listens at 500 kHz by itself, and pulls
// its IRQ wire high when it has heard something. Register numbers are from the data sheet, v1-04.
// The radio uses the XIAO's usual I2C pins, so this speaks I2C on two others, in plain code.
#pragma once
#include <Arduino.h>

class As3935 {
 public:
  enum Event : uint8_t { kNothing, kNoise, kDisturbance, kLightning, kNewDistance };

  As3935(uint8_t clock, uint8_t data, uint8_t irq) : clock_(clock), data_(data), irq_(irq) {}

  void begin() {
    release(data_);
    release(clock_);
    // The chip drives this wire both ways. The pull only matters when the wire is off.
    pinMode(irq_, INPUT_PULLDOWN);
  }

  // Sets the chip up, tunes its antenna to 500 kHz and starts to listen. Takes about four seconds.
  // sensitivity: 10 hears the most, 1 is the least easily fooled.
  bool start(int32_t sensitivity) {
    running_ = false;
    noiseLevel_ = kFirstNoiseLevel;
    sensitivity_ = sensitivity;
    uint8_t first = 0;
    if (!write(0x3C, 0x96)) return false;  // all registers to their first values
    delay(3);
    if (!read(0x00, first) || first != kIndoor) return false;
    if (!tune() || !setLevels() || !calibrate()) return false;
    running_ = true;
    return true;
  }

  bool running() const { return running_; }
  uint32_t antennaHz() const { return antennaHz_; }
  uint8_t noiseLevel() const { return noiseLevel_; }

  void setSensitivity(int32_t sensitivity) {
    if (sensitivity == sensitivity_) return;
    sensitivity_ = sensitivity;
    if (running_ && !setLevels()) running_ = false;
  }

  // What it has heard since the last call. km is only set for lightning and a new distance.
  Event listen(uint8_t& km) {
    if (!running_ || digitalRead(irq_) == LOW) return kNothing;
    delay(3);  // the data sheet asks for 2 ms
    uint8_t what = 0, distance = 0;
    if (!read(0x03, what) || !read(0x07, distance)) {
      running_ = false;
      return kNothing;
    }
    km = distance & 0x3F;
    switch (what & 0x0F) {
      case 0x01: return kNoise;
      case 0x04: return kDisturbance;
      case 0x08: return kLightning;
      case 0x00: return kNewDistance;
      default: return kNothing;
    }
  }

  // Allows for a higher steady noise, or a lower one again. False at the end of the scale.
  bool allowNoise(bool more) {
    const uint8_t next = more ? noiseLevel_ + 1 : noiseLevel_ - 1;
    if (next > kLastNoiseLevel || next < kFirstNoiseLevel) return false;
    noiseLevel_ = next;
    if (!setLevels()) running_ = false;
    return running_;
  }

  // Looks whether the chip still has its settings, and whether its antenna still swings at 500 kHz
  // and the IRQ wire tells so. That tests everything but the reception itself.
  bool selfTest() {
    uint8_t r0 = 0, r1 = 0, r2 = 0;
    if (!running_ || !read(0x00, r0) || !read(0x01, r1) || !read(0x02, r2)) return running_ = false;
    if (r0 != kIndoor || r1 != levels() || (r2 & 0x3F) != rejection()) return running_ = false;
    const uint32_t hz = measure(tuning_, 60);
    return running_ = showAntenna(false) && inTune(hz, 60);
  }

  // Switches the receiver off, so that our own radio cannot be taken for lightning.
  void rest() {
    if (running_ && !write(0x00, kIndoor | 1)) running_ = false;
  }
  void wake() {
    if (running_ && !(write(0x00, kIndoor) && calibrate())) running_ = false;
  }

 private:
  static constexpr uint8_t kAddress = 0x03;
  static constexpr uint8_t kIndoor = 0x24;  // amplifier gain for indoors, and awake
  static constexpr uint8_t kFirstNoiseLevel = 2, kLastNoiseLevel = 7;
  static constexpr uint32_t kWantedHz = 500000;
  static constexpr uint32_t kDivider = 128;

  uint8_t rejection() const { return sensitivity_ < 1 ? 9 : sensitivity_ > 10 ? 0 : 10 - sensitivity_; }
  uint8_t levels() const { return noiseLevel_ << 4 | rejection(); }
  // The threshold and the spike rejection go together. Both are 2 in a new chip: sensitivity 8.
  bool setLevels() { return write(0x01, levels()) && write(0x02, 0xC0 | rejection()); }

  // ---------- Antenna ----------

  bool showAntenna(bool on) {
    return write(0x03, on ? 0xC0 : 0x00) && write(0x08, (on ? 0x80 : 0x00) | tuning_);
  }

  // The chip shows its antenna's swing on the IRQ wire, divided by 128. Counts it for this long.
  uint32_t measure(uint8_t tuning, uint32_t ms) {
    tuning_ = tuning;
    if (!showAntenna(true)) return 0;
    delay(5);
    edges() = 0;
    attachInterrupt(digitalPinToInterrupt(irq_), countEdge, RISING);
    const uint32_t from = millis();
    delay(ms);
    const uint32_t counted = edges(), took = millis() - from;
    detachInterrupt(digitalPinToInterrupt(irq_));
    return took ? static_cast<uint32_t>(static_cast<uint64_t>(counted) * kDivider * 1000 / took) : 0;
  }
  // The data sheet asks for 3.5% or better. A short measurement may be a few edges off.
  static bool inTune(uint32_t hz, uint32_t ms) {
    const uint32_t off = hz > kWantedHz ? hz - kWantedHz : kWantedHz - hz;
    return off <= kWantedHz * 35 / 1000 + 3 * kDivider * 1000 / ms;
  }
  bool tune() {
    constexpr uint32_t ms = 250;
    uint8_t best = 0;
    uint32_t bestHz = 0;
    for (uint8_t i = 0; i < 16; i++) {
      const uint32_t hz = measure(i, ms);
      const uint32_t off = hz > kWantedHz ? hz - kWantedHz : kWantedHz - hz;
      const uint32_t bestOff = bestHz > kWantedHz ? bestHz - kWantedHz : kWantedHz - bestHz;
      if (off < bestOff) {
        best = i;
        bestHz = hz;
      }
    }
    tuning_ = best;
    antennaHz_ = bestHz;
    return showAntenna(false) && inTune(bestHz, ms);
  }

  // Sets the chip's two clocks by its antenna. Needed after every start and every rest.
  bool calibrate() {
    delay(3);
    if (!write(0x3D, 0x96) || !write(0x08, 0x40 | tuning_)) return false;
    delay(3);
    if (!write(0x08, tuning_)) return false;
    uint8_t slow = 0, fast = 0, old = 0;
    if (!read(0x3A, slow) || !read(0x3B, fast)) return false;
    read(0x03, old);  // forget what the switching may have set off
    return (slow & 0xC0) == 0x80 && (fast & 0xC0) == 0x80;
  }

  static volatile uint32_t& edges() {
    static volatile uint32_t count = 0;
    return count;
  }
  static void countEdge() { edges() = edges() + 1; }

  // ---------- Registers ----------

  bool write(uint8_t reg, uint8_t value) {
    startBus();
    const bool good = put(kAddress << 1) && put(reg) && put(value);
    stopBus();
    return good;
  }
  bool read(uint8_t reg, uint8_t& value) {
    startBus();
    bool good = put(kAddress << 1) && put(reg);
    if (good) {
      startBus();
      good = put(kAddress << 1 | 1);
      if (good) value = get();
    }
    stopBus();
    return good;
  }

  // ---------- I2C: a wire is pulled to 0 V, or let go ----------

  void low(uint8_t pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    delayMicroseconds(4);
  }
  void release(uint8_t pin) {
    pinMode(pin, INPUT_PULLUP);
    delayMicroseconds(4);
  }
  void startBus() {
    release(data_);
    release(clock_);
    low(data_);
    low(clock_);
  }
  void stopBus() {
    low(data_);
    release(clock_);
    release(data_);
  }
  bool getBit() {
    release(data_);
    release(clock_);
    const bool bit = digitalRead(data_) == HIGH;
    low(clock_);
    return bit;
  }
  void putBit(bool bit) {
    if (bit) release(data_);
    else low(data_);
    release(clock_);
    low(clock_);
  }
  // Returns whether the chip acknowledged it.
  bool put(uint8_t byte) {
    for (int i = 7; i >= 0; i--) putBit(byte >> i & 1);
    return !getBit();
  }
  uint8_t get() {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) byte = byte << 1 | getBit();
    putBit(true);  // only one byte is wanted
    return byte;
  }

  const uint8_t clock_, data_, irq_;
  bool running_ = false;
  int32_t sensitivity_ = 8;
  uint8_t noiseLevel_ = kFirstNoiseLevel, tuning_ = 0;
  uint32_t antennaHz_ = 0;
};
