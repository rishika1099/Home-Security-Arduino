// A pretend Uno for testing the version 2 sketch on a computer.
#pragma once
#include <cstdio>
#include <cstring>
#include <string>
typedef unsigned char byte;
enum { LOW, HIGH };
enum { INPUT, OUTPUT, INPUT_PULLUP };
enum { A0 = 14, A1, A2, A3, A4, A5 };
#define B00000 0
#define B00001 1
#define B00010 2
#define B00011 3
#define B00100 4
#define B00101 5
#define B00110 6
#define B00111 7
#define B01000 8
#define B01001 9
#define B01010 10
#define B01011 11
#define B01100 12
#define B01101 13
#define B01110 14
#define B01111 15
#define B10000 16
#define B10001 17
#define B10010 18
#define B10011 19
#define B10100 20
#define B10101 21
#define B10110 22
#define B10111 23
#define B11000 24
#define B11001 25
#define B11010 26
#define B11011 27
#define B11100 28
#define B11101 29
#define B11110 30
#define B11111 31
struct Uno {
  unsigned long us = 0;
  int adc[20] = {}, out[20] = {}, mode[20] = {};
  float cm = 0;
  int tilt = HIGH;
  char key = 0;
  std::string presses;           // Keys waiting to be pressed
  unsigned long pressAt = 0, pressMs = 100, gapMs = 100;
  std::string serial, lcd[2];
  int col = 0, row = 0;
};
extern Uno uno;
void tick(); // Called whenever time passes
inline unsigned long millis() { return uno.us / 1000; }
// Moves the clock on, pressing and releasing queued keys as it goes
inline void spend(unsigned long us) {
  uno.us += us;
  if (uno.key && uno.us >= uno.pressAt + uno.pressMs * 1000) { uno.key = 0; uno.pressAt = uno.us + uno.gapMs * 1000; }
  if (!uno.key && !uno.presses.empty() && uno.us >= uno.pressAt) {
    uno.key = uno.presses[0]; uno.presses.erase(0, 1); uno.pressAt = uno.us;
  }
}
inline void delay(int ms) { for (int i = 0; i < ms; i++) { spend(1000); tick(); } }
inline void delayMicroseconds(int n) { spend(n); }
inline void pinMode(int p, int m) { uno.mode[p] = m; }
inline void digitalWrite(int p, int v) { uno.out[p] = v; }
inline int analogRead(int p) { spend(100); return uno.adc[p]; }
inline int digitalRead(int p) {
  if (p == A3) return uno.tilt;
  static const char *rows[] = {"123A", "456B", "789C", "*0#D"};
  static const int rowPin[] = {12, 11, 5}, colPin[] = {4, 3, 2};
  for (int c = 0; c < 3; c++) if (colPin[c] == p)
    for (int r = 0; r < 4; r++) if (uno.key && rows[r][c] == uno.key)
      if (r == 3 || (uno.mode[rowPin[r]] == OUTPUT && uno.out[rowPin[r]] == LOW)) return LOW;
  return HIGH;
}
inline unsigned long pulseIn(int, int, unsigned long timeout) {
  unsigned long t = uno.cm * 2 / 0.034;
  spend(t && t < timeout ? t : timeout);
  return t < timeout ? t : 0;
}
struct SerialPort {
  void begin(int) {}
  void print(const char *s) { uno.serial += s; }
  void print(int n) { uno.serial += std::to_string(n); }
  void print(double n) { uno.serial += std::to_string(n); }
  template <class T> void println(T v) { print(v); uno.serial += "\n"; }
};
extern SerialPort Serial;
struct LiquidCrystal_I2C {
  LiquidCrystal_I2C(int, int, int) { clear(); }
  void init() {}
  void backlight() {}
  void createChar(int, byte *) {}
  void clear() { spend(3500); uno.lcd[0] = uno.lcd[1] = std::string(16, ' '); }
  void setCursor(int c, int r) { spend(1500); uno.col = c; uno.row = r; }
  void put(char c) { spend(1500); if (uno.col < 16) uno.lcd[uno.row][uno.col++] = c; }
  void print(const char *s) { while (*s) put(*s++); }
  void write(byte n) { put('a' + n); }
};
