// Scenario tests for home_security_v2.ino. Exits with 1 if any check fails.
#include "../../home_security_v2/home_security_v2.ino"
#include <set>
#include <cstdlib>
Uno uno;
SerialPort Serial;
std::set<std::string> seen;
bool buzzed;
int failures = 0;

std::string trim(std::string s) { s.erase(s.find_last_not_of(' ') + 1); return s; }
std::string screen() { return trim(uno.lcd[0]) + "|" + trim(uno.lcd[1]); }
void tick() { seen.insert(screen()); buzzed |= uno.out[6]; }

void run(int ms) {
  seen.clear(); buzzed = false; uno.serial.clear();
  for (unsigned long end = millis() + ms; millis() < end;) { loop(); tick(); }
}
// Presses keys on the clock, even in the middle of an alarm or a display update
void type(const char *keys, int ms = 100) {
  uno.presses = keys; uno.pressMs = ms; uno.gapMs = 100; uno.pressAt = uno.us;
  while (!uno.presses.empty() || uno.key) loop();
  for (unsigned long e = millis() + ms; millis() < e;) loop();
}
int texts() { int n = 0; for (size_t p = 0; (p = uno.serial.find("TEXT SENT", p)) != std::string::npos; p++) n++; return n; }
bool texted(const char *s) { return uno.serial.find(s) != std::string::npos; }
std::string leds() { return std::to_string(uno.out[13]) + std::to_string(uno.out[8]) + std::to_string(uno.out[7]); }
void check(bool ok, const char *what) { printf("%s %s\n", ok ? "ok  " : "FAIL", what); failures += !ok; }
void celsius(float t) { uno.adc[A1] = (t * 10 + 500) / 5000 * 1023 + 1; }

int main() {
  celsius(25); uno.adc[A0] = 85; uno.cm = 300;
  setup();
  run(500);
  check(screen() == "DISARMED|PIN# to arm" && !buzzed && texts() == 0, "starts disarmed and quiet");

  uno.adc[A2] = 1023; uno.cm = 50; uno.tilt = LOW; run(3000);
  check(!buzzed && leds() == "000" && texts() == 0, "disarmed: movement and tilt are ignored");
  uno.adc[A2] = 0; uno.tilt = HIGH;

  celsius(90); run(2000);
  check(seen.count("FIRE ALERT!!|") && buzzed && texts() == 1, "fire works while disarmed, one text");
  celsius(25); uno.adc[A0] = 100; run(2000);
  check(seen.count("SMOKE ALERT!!|") && buzzed && texts() == 1, "smoke works while disarmed, one text");
  uno.adc[A0] = 99; run(500);
  check(screen() == "DISARMED|PIN# to arm" && !uno.out[6], "clears when the smoke goes");

  type("12", 60); run(100);
  check(screen() == "Enter PIN then #|**", "typed digits show as stars");
  type("*"); run(100);
  check(screen() == "DISARMED|PIN# to arm", "* clears the entry");
  type("9999#"); run(100); check(!armed && screen() == "Wrong PIN|", "wrong PIN does nothing");
  type("56"); run(6000); type("1234#"); check(armed, "stale digits are dropped after 5 seconds");
  run(500); check(screen() == "ARMED|PIN# to disarm" && !buzzed, "armed screen");
  type("7890#"); check(armed, "wrong PIN does not disarm"); run(1500);

  struct { float cm; const char *leds, *warn, *line, *text; int count; } cases[] = {
    {210, "100", "Motion Detected|  CAUTION!!", "Intruder is|  approaching", "approaching", 1},
    {130, "110", "Motion Detected|  ALERT!!", "Intruder's close| to the premises", "close to the house", 1},
    {50, "111", "Motion Detected|  WARNING!!", "Intruder is|  very close", "very close", 1},
  };
  for (auto &c : cases) {
    uno.adc[A2] = 1023; uno.cm = c.cm; run(4000);
    check(seen.count(c.warn) && seen.count(c.line) && leds() == c.leds && buzzed && texts() == c.count && texted(c.text), c.warn);
    uno.adc[A2] = 0; run(2000); run(200);
    check(leds() == "000" && !uno.out[6] && screen() == "ARMED|PIN# to disarm", "  clears when movement stops");
  }
  uno.adc[A2] = 1023; uno.cm = 0; run(2000);
  check(leds() == "000" && buzzed && texted("Movement detected"), "movement with no echo is not called very close");
  uno.cm = 210; run(3000); uno.cm = 50; run(4000);
  check(texts() == 1 && texted("very close"), "a new text when the intruder gets closer");

  type("1234#"); run(200);
  check(!armed && !uno.out[6] && leds() == "000" && screen() == "DISARMED|PIN# to arm", "PIN typed during an alarm disarms it");
  uno.adc[A2] = 0;

  type("1234#"); uno.tilt = LOW; run(1000); uno.tilt = HIGH; run(2000);
  check(doorForced && buzzed && seen.count("DOOR FORCED!!|PIN# to disarm"), "tilt alarm stays on after the door closes");
  type("1234#"); run(200);
  check(!armed && !uno.out[6], "PIN clears the tilt alarm");
  int quick = 0;
  for (int i = 0; i < 50; i++) { // Quick 20 ms taps, at 50 different moments
    armed = doorForced = true; tiltAtRest = uno.tilt; clearEntry(); run(1000 + i * 13);
    type("1234#", 20); quick += !armed;
  }
  printf("     %d of 50 quick PINs accepted\n", quick);
  check(quick == 50, "quick taps are never missed during an alarm");
  armed = doorForced = false; run(200);
  type("9999#1234#", 60); check(armed, "PIN can be retried straight after a wrong one");
  type("1234#"); uno.tilt = LOW; type("1234#"); run(1000);
  check(armed && !doorForced, "sensor mounted the other way up still works");

  type("1234#"); type("0*456789#"); check(!armed, "every other key can be typed");
  for (const char *k = "1234567890"; *k; k++) { type("*"); char s[] = {*k, 0}; type(s); if (entry[0] != *k) check(false, "key mapping"); }
  return failures > 0;
}
