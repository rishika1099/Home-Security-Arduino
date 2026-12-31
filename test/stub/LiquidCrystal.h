// Just enough of the Arduino API to compile the sketch on a computer and log
// what it does. Inputs come from the command line: distance_us, A1, A0, A5.
#pragma once
#include <cstdio>
#include <string>
typedef unsigned char byte;
enum { LOW, HIGH };
enum { INPUT, OUTPUT };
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
extern int echoUs, adc[20];
inline void pinMode(int, int) {}
inline void digitalWrite(int p, int v) { printf("W %d %d\n", p, v); }
inline int analogRead(int p) { return adc[p]; }
inline void delay(int ms) { printf("D %d\n", ms); }
inline void delayMicroseconds(int) {}
inline unsigned long pulseIn(int, int) { return echoUs; }
struct SerialPort {
  void begin(int) {}
  void out(std::string s) {
    printf("S \"");
    for (char c : s) c == '\r' ? printf("\\r") : c == '\n' ? printf("\\n") : c == '\t' ? printf("\\t") : putchar(c);
    printf("\"\n");
  }
  static std::string str(const char *s) { return s; }
  static std::string str(int n) { return std::to_string(n); }
  static std::string str(double f) { char b[32]; snprintf(b, sizeof b, "%.2f", f); return b; }
  template <class T> void print(T v) { out(str(v)); }
  template <class T> void println(T v) { out(str(v) + "\r\n"); }
  void println() { out("\r\n"); }
};
extern SerialPort Serial;
struct LiquidCrystal {
  LiquidCrystal(int, int, int, int, int, int) {}
  void begin(int, int) {}
  void createChar(int, byte *) {}
  void home() {}
  void clear() { puts("X"); }
  void setCursor(int c, int r) { printf("C %d %d\n", c, r); }
  void print(const char *s) { printf("P %s\n", s); }
  void write(byte n) { printf("G %d\n", n); }
};
