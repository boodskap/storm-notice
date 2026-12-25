// Decides from single events whether a thunderstorm is near, and whether the sensor can hear at
// all. No Arduino code, so it can be tested on a computer.
#pragma once
#include <stdint.h>

namespace storm {

constexpr uint8_t kOutOfRange = 63;  // the chip's own code for "further than it can tell"
constexpr uint8_t kOverhead = 1;     // and for "the storm is overhead"

struct Rules {
  uint8_t warnKm;         // warn when the storm is this near, or nearer
  uint8_t holdMinutes;    // the warning stays this long after the last lightning that was so near
  uint8_t eventsToTrust;  // this many events within 15 minutes are taken for a storm
};

class StormLogic {
 public:
  // Lets time pass. Call it before the events that were heard in that time.
  void pass(uint32_t ms, const Rules& rules) {
    sinceNearMs_ = add(sinceNearMs_, ms);
    sinceHeardMs_ = add(sinceHeardMs_, ms);
    windowMs_ += ms;
    minuteMs_ += ms;
    for (int i = 0; minuteMs_ >= kMinuteMs; i++) {
      minuteMs_ -= kMinuteMs;
      if (i >= kMinutes) continue;  // everything is forgotten by now
      minute_ = (minute_ + 1) % kMinutes;
      heard_[minute_] = 0;
    }
    if (windowMs_ >= kWindowMs) {
      // Deaf for more than half of the last ten minutes. It counts as hearing again below a quarter.
      if (deafMs_ > windowMs_ / 2) deaf_ = true;
      else if (deafMs_ < windowMs_ / 4) deaf_ = false;
      windowMs_ = deafMs_ = 0;
    }
    const uint32_t hold = rules.holdMinutes * kMinuteMs;
    if (near_ && sinceNearMs_ >= hold) near_ = false;
    if (storm_ && sinceHeardMs_ >= hold) {
      storm_ = near_ = false;
      km_ = kOutOfRange;
    }
  }

  void lightning(uint8_t km, const Rules& rules) {
    if (heard_[minute_] < 255) heard_[minute_]++;
    sinceHeardMs_ = 0;
    if (heardIn(15) >= rules.eventsToTrust) storm_ = true;
    distance(km, rules);
    if (storm_ && km_ <= rules.warnKm) sinceNearMs_ = 0;
  }

  // The chip also changes its estimate without new lightning, when it forgets old events.
  void distance(uint8_t km, const Rules& rules) {
    km_ = km;
    if (storm_ && km_ <= rules.warnKm && !near_) {
      near_ = true;
      sinceNearMs_ = 0;
    }
  }

  // The chip could not listen for this long, because of noise or a disturbance.
  void couldNotHear(uint32_t ms) { deafMs_ += ms; }

  bool storm() const { return storm_; }
  bool warn() const { return near_; }
  bool deaf() const { return deaf_; }
  // Kilometres to the front of the storm, 0 for overhead. False when it is not known.
  bool distanceKm(uint8_t& km) const {
    if (!storm_ || km_ == kOutOfRange) return false;
    km = km_ == kOverhead ? 0 : km_;
    return true;
  }
  // Events in the last minutes, up to 60, also those that were too few for a storm.
  uint16_t heardIn(int minutes) const {
    uint16_t sum = 0;
    for (int i = 0; i < minutes && i < kMinutes; i++) sum += heard_[(minute_ + kMinutes - i) % kMinutes];
    return sum;
  }

 private:
  static constexpr int kMinutes = 60;
  static constexpr uint32_t kMinuteMs = 60000, kWindowMs = 600000, kLongest = 0x7FFFFFFF;
  static uint32_t add(uint32_t a, uint32_t b) { return a + b > kLongest ? kLongest : a + b; }

  uint8_t heard_[kMinutes] = {};
  uint8_t minute_ = 0, km_ = kOutOfRange;
  uint32_t minuteMs_ = 0, windowMs_ = 0, deafMs_ = 0;
  uint32_t sinceNearMs_ = kLongest, sinceHeardMs_ = kLongest;
  bool storm_ = false, near_ = false, deaf_ = false;
};

}  // namespace storm
