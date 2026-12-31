# Home Security System

An Arduino Uno that watches a house for intruders, fire and smoke, and warns with a buzzer, LEDs and a 16x2 display. Built for the Internet of Things course (CSE3009) at VIT Vellore, originally in Tinkercad Circuits. This is a recreation from the project report.

There are two versions:

- **Report version** (`home_security.ino`): the original project. Everything below is about this one unless it says otherwise.
- **Version 2** (`home_security_v2/`): adds a PIN keypad, a door sensor, simulated text alerts, a two-wire display and LED resistors. See [Version 2](#version-2).

## Run it

Open `index.html` in a browser. Pick a scenario from the report, or move the sliders yourself.

The page runs `home_security.ino` itself: the sketch is translated to JavaScript when the page loads. After editing the sketch or anything in `simulator/`, rebuild the page with `node build.js`.

## What it does

| Situation | Display | LEDs on | Buzzer |
|---|---|---|---|
| Movement, 170 to 250 cm away | CAUTION!!, Intruder is approaching | 1 | short beep |
| Movement, 90 to 170 cm away | ALERT!!, Intruder's close to the premises | 2 | short beep |
| Movement, under 90 cm away | WARNING!!, Intruder is very close | 3 | on |
| 80 °C or hotter | FIRE ALERT!! | | pulsing |
| Gas reading of 100 or more | SMOKE ALERT!! | | pulsing |

## Build it in Tinkercad

Create a new Circuit, add the parts, wire them as below, then open Code, choose Text, and paste in `home_security.ino`.

Connect Uno 5V to the breadboard + rail and Uno GND to the - rail first.

| Part | Pin | Goes to |
|---|---|---|
| LED 1, 2, 3 | anode | 13, 8, 7 |
| | cathode | GND |
| Piezo buzzer | positive | 6 |
| | negative | GND |
| HC-SR04 (4-pin ultrasonic) | VCC, GND | 5V, GND |
| | TRIG, ECHO | 9, 10 |
| TMP36 temperature sensor | power, GND | 5V, GND |
| | Vout | A1 |
| PIR sensor | power, GND | 5V, GND |
| | signal | A5 |
| Gas sensor | A1, H1, A2 | 5V |
| | H2 | GND |
| | B1 | GND through a 1 kΩ resistor |
| | B2 | A0 |
| LCD 16x2 | GND, V0, RW | GND |
| | VCC | 5V |
| | RS, E | 12, 11 |
| | DB4, DB5, DB6, DB7 | 5, 4, 3, 2 |
| | LED anode | 5V |
| | LED cathode | GND through a 1 kΩ resistor |

The last row differs from the report. There the resistor was placed but the LCD pin was never connected to it, so the display backlight stayed off.

The resistor values are read from the colour bands in a small screenshot. On real hardware, also put a 220 Ω resistor in series with each LED. Tinkercad also warns about this: without one, each lit LED draws 53.5 mA from a pin rated for 40 mA.

In Tinkercad, the smoke cloud starts next to the gas sensor and sets off SMOKE ALERT straight away. Click the gas sensor and drag the cloud away to clear it.

## Version 2

`home_security_v2/home_security_v2.ino` runs in Tinkercad or on a real Uno. It does not run in `index.html`.

- **Keypad:** type `1234` then `#` to arm or disarm, and `*` to clear. Change `PIN_CODE` at the top of the sketch before using it for real.
- **Fire and smoke** always set off the alarm. **Movement and the door sensor** only do when the system is armed.
- **Door sensor:** tilting it while armed shows DOOR FORCED!! and sounds the buzzer until someone types the PIN, even if the door is closed again.
- **Text alerts:** Tinkercad has no phone or WiFi module, so each text is printed in the Serial Monitor as `*** TEXT SENT (simulated)`. One is sent when something starts, and another only if an intruder gets closer. To send real texts, put the commands for a GSM module in `sendText()`.

Start from the wiring table above, without the old LCD, and make these changes:

| Part | Pin | Goes to |
|---|---|---|
| LCD 16x2 (I2C), type PCF8574, address 0x27 | GND, VCC | GND, 5V |
| | SDA, SCL | A4, A5 |
| LED 1, 2, 3 | cathode | GND through a 220 Ω resistor each |
| PIR sensor | signal | A2 (was A5) |
| Tilt sensor | either end | A3 |
| | other end | GND |
| Keypad 4x4 | rows 1, 2, 3 | 12, 11, 5 |
| | row 4 | GND |
| | columns 1, 2, 3 | 4, 3, 2 |
| | column 4 (A to D) | not connected |

Row 4 goes to GND because the Uno has one pin too few. The sketch still reads all 12 keys it needs.

On a real Uno, install the LiquidCrystal I2C library first.

## Tests

`node --test` (needs Node and a C++ compiler) checks every scenario in the report, and checks that the simulator does the same thing as the sketch compiled as C++ over 480 combinations of inputs. It also runs version 2 through its own scenarios: PINs, arming, the door sensor, each alarm and its texts.

## Changes from the report

The sketch matches the report except for one fix: when movement stops, the LEDs turn off and the display clears. In the original, the LEDs stayed on once lit, and "Motion Detected" could stay on the display.

The report also describes an earlier GSM design that would text the owner. That part was never in the Tinkercad circuit and is not included here.
