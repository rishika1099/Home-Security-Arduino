#include "../home_security.ino"
#include <cstdlib>
int echoUs, adc[20];
SerialPort Serial;
int main(int, char **v) {
  echoUs = atoi(v[1]); adc[A1] = atoi(v[2]); adc[A0] = atoi(v[3]); adc[A5] = atoi(v[4]);
  setup();
  loop();
}
