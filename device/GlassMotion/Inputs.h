#pragma once
#include <Wire.h>
#include "Swipe.h"
namespace inputs {
constexpr uint8_t tp = 0x5a, pm = 0x34, keyBit = 8;
static bool touch = false, key = false;
static Swipe gesture;
static uint32_t points = 0, swipes = 0, presses = 0, errors = 0, lastKey = 0, lastTap = 0;
static int px = -1, py = -1;
static volatile bool ready = false;
static void ARDUINO_ISR_ATTR signalTouch() { ready = true; }
static bool send(uint8_t addr, uint8_t reg, int data = -1, int ack = -1) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (data >= 0)
    Wire.write(uint8_t(data));
  if (ack >= 0)
    Wire.write(uint8_t(ack));
  return Wire.endTransmission() == 0;
}
static int readPM(uint8_t reg) {
  Wire.beginTransmission(pm);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(pm, size_t(1)) != 1)
    return -1;
  return Wire.read();
}
static void init() {
  pinMode(11, INPUT_PULLUP);
  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
  delay(12);
  digitalWrite(2, HIGH);
  delay(130);
  if (!Wire.begin(15, 14, 400000))
    return;
  Wire.setTimeOut(12);
  Wire.beginTransmission(tp);
  touch = Wire.endTransmission() == 0;
  if (touch)
    attachInterrupt(11, signalTouch, FALLING);
  if (readPM(3) == 0x4a) {
    int en = readPM(0x41);
    if (en >= 0 && send(pm, 0x49, keyBit) && send(pm, 0x41, en | keyBit)) {
      int check = readPM(0x41);
      key = check >= 0 && (check & keyBit);
    }
  }
}
static bool pressed(uint32_t now) {
  if (!key || now - lastKey < 36)
    return false;
  lastKey = now;
  int status = readPM(0x49);
  if (status < 0) {
    ++errors;
    return false;
  }
  if (!(status & keyBit))
    return false;
  if (!send(pm, 0x49, keyBit)) {
    ++errors;
    return false;
  }
  if (now - lastTap < 240)
    return false;
  lastTap = now;
  ++presses;
  return true;
}
static int direction(uint32_t now, bool awake) {
  if (!touch || (!ready && digitalRead(11)))
    return 0;
  ready = false;
  uint8_t b[15];
  if (!send(tp, 0xd0, 0) || Wire.requestFrom(tp, sizeof b) != sizeof b) {
    ++errors;
    return 0;
  }
  for (auto &v : b)
    v = Wire.read();
  if (!send(tp, 0xd0, 0, 0xab)) {
    ++errors;
    return 0;
  }
  if (b[6] != 0xab)
    return 0;
  if (!awake || (b[5] & 127) != 1 || (b[0] & 15) != 6) {
    gesture.reset();
    return 0;
  }
  int x = (b[1] << 4) | (b[3] >> 4), y = (b[2] << 4) | (b[3] & 15);
  if (x >= 466 || y >= 466)
    return 0;
  px = x;
  py = y;
  ++points;
  int step = gesture.point(x, y, now);
  if (step)
    ++swipes;
  return step;
}
} // namespace inputs
