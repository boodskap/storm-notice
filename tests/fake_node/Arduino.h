// Just enough of Arduino to run the sketch on a computer, with a pretend AS3935 on the wires.
// Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, INPUT_PULLUP, INPUT_PULLDOWN, RISING, D0 = 0, D6 = 6, D7 = 7 };
struct FakePower { uint32_t DCDCEN = 1; };
extern FakePower fakePower;
#define NRF_POWER (&fakePower)

uint32_t millis();
void delay(uint32_t ms);
inline void delayMicroseconds(uint32_t) {}
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t level);
int digitalRead(uint8_t pin);
inline uint8_t digitalPinToInterrupt(uint8_t pin) { return pin; }
void attachInterrupt(uint8_t pin, void (*call)(), int mode);
void detachInterrupt(uint8_t pin);
