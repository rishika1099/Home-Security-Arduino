# Home Security System

An Arduino Uno that watches a house for intruders, fire, smoke and forced doors, and warns with a buzzer, LEDs, a 16x2 display and text alerts. Built in Tinkercad Circuits for the Internet of Things course (CSE3009) at VIT Vellore.

![The circuit in Tinkercad: keypad, Arduino Uno, sensors, LEDs, buzzer and display](images/circuit.png)

[Open the circuit in Tinkercad](https://www.tinkercad.com/things/9njHJi4CjzK) to run it yourself.

## How to use it

Type `1234` then `#` on the keypad to arm or disarm. Press `*` to clear a typo. Change `PIN_CODE` at the top of the sketch before using it for real.

Fire and smoke always set off the alarm. Movement and the door sensor only do when the system is armed.

| Situation | Display | LEDs on | Buzzer |
|---|---|---|---|
| Movement, 170 to 250 cm away | CAUTION!!, Intruder is approaching | 1 | short beep |
| Movement, 91 to 170 cm away | ALERT!!, Intruder's close to the premises | 2 | short beep |
| Movement, 90 cm away or less | WARNING!!, Intruder is very close | 3 | on |
| Door or window forced | DOOR FORCED!! | | sounds until the PIN is typed |
| 80 °C or hotter | FIRE ALERT!! | | sounds |
| Gas reading of 100 or more | SMOKE ALERT!! | | sounds |

Each alarm also sends a text. Tinkercad has no phone or WiFi module, so texts are printed in the Serial Monitor as `*** TEXT SENT (simulated)`. To send real ones, put the commands for a GSM module in `sendText()`.

## Build it in Tinkercad

Create a new Circuit, add the parts and wire them as below. Then open Code, choose Text, and paste in `home_security/home_security.ino`.

Connect Uno 5V to the breadboard + rail and Uno GND to the - rail first.

| Part | Pin | Goes to |
|---|---|---|
| Keypad 4x4 | rows 1, 2, 3 | 12, 11, 5 |
| | row 4 | GND |
| | columns 1, 2, 3 | 4, 3, 2 |
| | column 4 (A to D) | not connected |
| LCD 16x2 (I2C), type PCF8574, address 0x27 | GND, VCC | GND, 5V |
| | SDA, SCL | A4, A5 |
| LED 1, 2, 3 | anode | 13, 8, 7 |
| | cathode | GND through a 220 Ω resistor each |
| Piezo buzzer | positive, negative | 6, GND |
| HC-SR04 (4-pin ultrasonic) | VCC, GND | 5V, GND |
| | TRIG, ECHO | 9, 10 |
| PIR sensor | power, GND | 5V, GND |
| | signal | A2 |
| Tilt sensor | either end | A3 |
| | other end | GND |
| TMP36 temperature sensor | power, GND | 5V, GND |
| | Vout | A1 |
| Gas sensor | A1, H1, A2 | 5V |
| | H2 | GND |
| | B1 | GND through a 1 kΩ resistor |
| | B2 | A0 |

Keypad row 4 goes to GND because the Uno has one pin too few. The sketch still reads all 12 keys it needs.

If SMOKE ALERT shows straight away, click the gas sensor and drag the smoke cloud away from it.

On a real Uno, install the LiquidCrystal I2C library first.

## Tests

`node --test` (needs Node and a C++ compiler) runs the sketch through PINs, arming, the door sensor, and each alarm and its texts.
