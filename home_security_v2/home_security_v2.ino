// Home security system, version 2: PIN keypad, door/window tilt sensor,
// I2C display and simulated text alerts.
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const char PIN_CODE[] = "1234"; // Change this. Type it, then press #

const int TRIGGER = 9, ECHO = 10, BUZZER = 6;
const int LED1 = 13, LED2 = 8, LED3 = 7;
const int GAS = A0, TEMPERATURE = A1, PIR = A2, TILT = A3;
const int ROWS[] = {12, 11, 5};  // Keypad rows 1 to 3. Row 4 goes to GND
const int COLS[] = {4, 3, 2};    // Keypad columns 1 to 3. Column 4 is not used
const char KEYS[4][4] = {"123", "456", "789", "*0#"};

LiquidCrystal_I2C lcd(0x27, 16, 2); // SDA on A4, SCL on A5

byte head[]   = {B00000, B00000, B00000, B00000, B00000, B01110, B01110, B01110};
byte body[]   = {B00100, B00100, B01110, B10101, B00100, B00100, B01010, B10001};
byte top[]    = {B01110, B01110, B01110, B01110, B01110, B01110, B01110, B01110};
byte bottom[] = {B00000, B00000, B00000, B01110, B01110, B01110, B00000, B00000};
byte cross[]  = {B00000, B00000, B10001, B01010, B00100, B01010, B10001, B00000};
byte lock[]   = {B11111, B10001, B10000, B11111, B11111, B11011, B11011, B11111};

bool armed = false;
bool doorForced = false;    // Stays on until the system is disarmed
int tiltAtRest = HIGH;      // Tilt reading when the system was armed
char entry[9] = "";         // Digits typed so far
int entryLength = 0;
unsigned long lastKeyAt = 0;
bool wrongPin = false;      // Show "Wrong PIN" for a moment
unsigned long wrongPinAt = 0;
bool interrupted = false;   // A key was pressed: stop the current screen
char shown[2][17];          // What is on the display now
bool fireTexted = false, smokeTexted = false, doorTexted = false;
int intruderTexted = 0;

// There is no phone module in Tinkercad, so texts go to the Serial Monitor.
// To send real ones, replace this body with the commands for a GSM module.
void sendText(const char *message)
{
  Serial.print("*** TEXT SENT (simulated): ");
  Serial.println(message);
}

void show(const char *line1, const char *line2)
{
  const char *lines[] = {line1, line2};
  for (int row = 0; row < 2; row++) {
    char padded[17];
    int i = 0;
    for (; i < 16 && lines[row][i]; i++) padded[i] = lines[row][i];
    for (; i < 16; i++) padded[i] = ' ';
    padded[16] = 0;
    // Only send what changed. The display is slow, and keys are missed meanwhile
    int first = 0, last = 15;
    while (first < 16 && padded[first] == shown[row][first]) first++;
    if (first == 16) continue;
    while (padded[last] == shown[row][last]) last--;
    strcpy(shown[row], padded);
    padded[last + 1] = 0;
    lcd.setCursor(first, row);
    lcd.print(padded + first);
  }
}

void clearDisplay()
{
  lcd.clear();
  memset(shown, ' ', sizeof shown);
}

char scanKeypad()
{
  // Row 4 is wired to GND, so its keys show up with no other row driven
  for (int c = 0; c < 3; c++)
    if (digitalRead(COLS[c]) == LOW) return KEYS[3][c];
  char key = 0;
  for (int r = 0; r < 3 && !key; r++) {
    pinMode(ROWS[r], OUTPUT);
    digitalWrite(ROWS[r], LOW);
    for (int c = 0; c < 3; c++)
      if (digitalRead(COLS[c]) == LOW) key = KEYS[r][c];
    pinMode(ROWS[r], INPUT);
  }
  return key;
}

// Returns each key once per press
char readKey()
{
  static char last = 0, reported = 0;
  static unsigned long changedAt = 0;
  char key = scanKeypad();
  if (key != last) {
    last = key;
    changedAt = millis();
  }
  if (millis() - changedAt < 10) return 0; // Debounce
  if (key == reported) return 0;
  reported = key;
  return key;
}

void clearEntry()
{
  entryLength = 0;
  entry[0] = 0;
}

void submitPin()
{
  bool correct = strcmp(entry, PIN_CODE) == 0;
  clearEntry();
  if (!correct) {
    wrongPinAt = millis();
    wrongPin = true;
    return;
  }
  armed = !armed;
  doorForced = false;
  doorTexted = false;
  intruderTexted = 0;
  tiltAtRest = digitalRead(TILT);
  Serial.println(armed ? "System armed" : "System disarmed");
}

void checkKeypad()
{
  char key = readKey();
  if (key) {
    interrupted = true;
    wrongPin = false;
    lastKeyAt = millis();
    if (key == '#') submitPin();
    else if (key == '*') clearEntry();
    else if (entryLength < 8) {
      entry[entryLength++] = key;
      entry[entryLength] = 0;
    }
  }
  if (entryLength && millis() - lastKeyAt > 5000) clearEntry();
}

// Like delay(), but the keypad keeps working. Returns false if a key was pressed.
bool waitFor(unsigned long ms)
{
  unsigned long start = millis();
  while (millis() - start < ms) {
    checkKeypad();
    if (interrupted) return false;
    delay(2);
  }
  return true;
}

void showPinEntry()
{
  char stars[9];
  int i = 0;
  for (; i < entryLength; i++) stars[i] = '*';
  stars[i] = 0;
  show("Enter PIN then #", stars);
}

void intruderScreens(int level)
{
  const char *warning[] = {"", "  CAUTION!!", "  ALERT!!", "  WARNING!!"};
  const char *line1[] = {"", "Intruder is", "Intruder's close", "Intruder is"};
  const char *line2[] = {"", "  approaching", " to the premises", "  very close"};
  const byte upper[] = {0, 5, 2, 0}, lower[] = {0, 4, 3, 1};

  show("Motion Detected", "");
  if (!waitFor(300) || level == 0) return;
  if (level < 3) digitalWrite(BUZZER, LOW);
  show("Motion Detected", warning[level]);
  if (!waitFor(200)) return;
  show(line1[level], line2[level]);
  if (!waitFor(300)) return;
  for (int i = 0; i < 16; i++) {
    clearDisplay();
    lcd.setCursor(i, 0);
    lcd.write(upper[level]);
    lcd.setCursor(i, 1);
    lcd.write(lower[level]);
    if (!waitFor(50)) break;
  }
  clearDisplay();
}

float readDistance()
{
  digitalWrite(TRIGGER, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIGGER, LOW);
  return pulseIn(ECHO, HIGH, 30000) * 0.034 / 2; // 0 means nothing in range
}

void setup()
{
  pinMode(TRIGGER, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(TILT, INPUT_PULLUP);
  for (int i = 0; i < 3; i++) {
    pinMode(ROWS[i], INPUT);
    pinMode(COLS[i], INPUT_PULLUP);
  }
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, head);
  lcd.createChar(1, body);
  lcd.createChar(2, top);
  lcd.createChar(3, bottom);
  lcd.createChar(4, cross);
  lcd.createChar(5, lock);
  clearDisplay();
}

void loop()
{
  interrupted = false;
  checkKeypad();

  float distance = readDistance();
  float temperature = (analogRead(TEMPERATURE) / 1023.0 * 5000 - 500) / 10;
  int gas = analogRead(GAS);
  bool fire = temperature >= 80;
  bool smoke = gas >= 100;
  // Fire and smoke always count. Movement and the door only count when armed
  bool motion = armed && analogRead(PIR) > 40;
  if (armed && digitalRead(TILT) != tiltAtRest) doorForced = true;

  int level = 0;
  if (motion && distance > 0) {
    if (distance <= 90) level = 3;
    else if (distance < 170) level = 2;
    else if (distance < 250) level = 1;
  }

  digitalWrite(LED1, level >= 1);
  digitalWrite(LED2, level >= 2);
  digitalWrite(LED3, level >= 3);
  digitalWrite(BUZZER, fire || smoke || doorForced || motion);

  // One text when something starts, not one every loop
  if (fire && !fireTexted) sendText("Fire! It is over 80 C at home.");
  fireTexted = fire;
  if (smoke && !smokeTexted) sendText("Smoke or gas detected at home.");
  smokeTexted = smoke;
  if (doorForced && !doorTexted) sendText("A door or window was forced open.");
  doorTexted = doorForced;
  // Another text only if the intruder gets closer
  if (!motion) intruderTexted = 0;
  else if (level + 1 > intruderTexted) {
    const char *messages[] = {"Movement detected outside.", "Intruder approaching.",
                              "Intruder close to the house.", "Intruder very close!"};
    sendText(messages[level]);
    intruderTexted = level + 1;
  }

  static unsigned long reportedAt = 0;
  if (millis() - reportedAt >= 5000) {
    reportedAt = millis();
    Serial.print("Distance ");
    Serial.print(distance);
    Serial.print(" cm, temperature ");
    Serial.print(temperature);
    Serial.print(" C, gas ");
    Serial.println(gas);
  }

  if (entryLength) {
    showPinEntry();
    waitFor(50);
    return;
  }
  if (wrongPin && millis() - wrongPinAt < 1000) {
    show("Wrong PIN", "");
    waitFor(50);
    return;
  }
  if (fire) {
    show("FIRE ALERT!!", "");
    if (!waitFor(300)) return;
  }
  if (smoke) {
    show("SMOKE ALERT!!", "");
    if (!waitFor(300)) return;
  }
  if (doorForced) {
    show("DOOR FORCED!!", "PIN# to disarm");
    if (!waitFor(500)) return;
  }
  if (motion) intruderScreens(level);
  else if (!fire && !smoke && !doorForced) {
    show(armed ? "ARMED" : "DISARMED", armed ? "PIN# to disarm" : "PIN# to arm");
    waitFor(50);
  }
}
