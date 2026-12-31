# Home Security System

An Arduino Uno that watches a house for intruders, fire and smoke, and warns with a buzzer, LEDs and a 16x2 display. Built for the Internet of Things course (CSE3009) at VIT Vellore, originally in Tinkercad Circuits. This is a recreation from the project report.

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

## Tests

`node --test` (needs Node and a C++ compiler) checks every scenario in the report, and checks that the simulator does the same thing as the sketch compiled as C++ over 480 combinations of inputs.

## Changes from the report

The sketch matches the report except for one fix: when movement stops, the LEDs turn off and the display clears. In the original, the LEDs stayed on once lit, and "Motion Detected" could stay on the display.

The report also describes an earlier GSM design that would text the owner. That part was never in the Tinkercad circuit and is not included here.
