#include <LiquidCrystal.h>
LiquidCrystal lcd(12,11,5,4,3,2); // RS, E, D4, D5, D6, D7

byte lock[] = {
  B11111, B10001, B10000, B11111,
  B11111, B11011, B11011, B11111
};

byte cross[] = {
  B00000, B00000, B10001, B01010,
  B00100, B01010, B10001, B00000
};

byte top[] = {
  B01110, B01110, B01110, B01110,
  B01110, B01110, B01110, B01110
};

byte bottom[] = {
  B00000, B00000, B00000, B01110,
  B01110, B01110, B00000, B00000
};

byte head[] = {
  B00000, B00000, B00000, B00000,
  B00000, B01110, B01110, B01110
};

byte body[] = {
  B00100, B00100, B01110, B10101,
  B00100, B00100, B01010, B10001
};

void setup()
{
  pinMode(9, OUTPUT);//trigger
  pinMode(10, INPUT);//Echo
  pinMode(6, OUTPUT);//Buzzer
  pinMode(13, OUTPUT);//LED 1
  pinMode(8, OUTPUT);//LED 2
  pinMode(7, OUTPUT);//LED 3
  pinMode(A0, INPUT);//Gas sensor
  pinMode(A1, INPUT);//Temperature sensor
  pinMode(A5, INPUT);//PIR sensor
  lcd.begin(16,2);
  lcd.createChar(0, head);
  lcd.createChar(1, body);
  lcd.createChar(2, top);
  lcd.createChar(3, bottom);
  lcd.createChar(4, cross);
  lcd.createChar(5, lock);
  lcd.home();
  Serial.begin(9600);
}

void loop()
{
  digitalWrite(9,0);
  delayMicroseconds(2);
  digitalWrite(9,1);
  delayMicroseconds(10);
  digitalWrite(9,0);
  float duration = pulseIn(10,1);
  float distance = duration *(float) 0.034 / 2;
  Serial.print("Distance = ");
  Serial.print(distance);
  Serial.println(" cms");
  float vout=analogRead(A1);
  float vout1=(vout/1023)*5000;
  float temp=(vout1-500)/10;
  if(temp>=80)
  {
    digitalWrite(6,HIGH);
    lcd.setCursor(0,0);
    lcd.print("FIRE ALERT!!");
    delay(300);
    lcd.clear();
  }
  else
  {
    digitalWrite(6,LOW);
  }
  Serial.print("Temperature = ");
  Serial.print(temp);
  Serial.println(" °C");
  Serial.println("\t");
  int gasSensor=analogRead(A0);
  if(gasSensor>=100)
  {
    digitalWrite(6,HIGH);
    lcd.setCursor(0,0);
    lcd.print("SMOKE ALERT!!");
    delay(300);
    lcd.clear();
  }
  else
  {
    digitalWrite(6,LOW);
  }
  Serial.print("Gas sensor = ");
  Serial.print(gasSensor);
  Serial.println();
  int sensorValue = analogRead(A5);
  if(sensorValue>40)
  {
    digitalWrite(6,HIGH);
    lcd.setCursor(0,0);
    lcd.print("Motion Detected");
    delay(300);
    if(distance >= 170.00 && distance < 250)
    {
      digitalWrite(6,LOW);
      digitalWrite(7,LOW);
      digitalWrite(8,LOW);
      digitalWrite(13,HIGH);
      lcd.setCursor(2,1);
      lcd.print("CAUTION!!");
      delay(200);
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Intruder is");
      lcd.setCursor(2,1);
      lcd.print("approaching");
      delay(300);
      lcd.clear();
      for (int i = 0; i <= 15; i++) {
        lcd.setCursor(i,0);
        lcd.write((byte)5);
        lcd.setCursor(i,1);
        lcd.write((byte)4);
        delay(50);
        lcd.clear();
      }
    }
    if(distance >= 90.00 && distance < 170)
    {
      digitalWrite(6,LOW);
      digitalWrite(7,LOW);
      digitalWrite(8,HIGH);
      digitalWrite(13,HIGH);
      lcd.setCursor(2,1);
      lcd.print("ALERT!!");
      delay(200);
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Intruder's close");
      lcd.setCursor(1,1);
      lcd.print("to the premises");
      delay(300);
      lcd.clear();
      for (int i = 0; i <= 15; i++) {
        lcd.setCursor(i,0);
        lcd.write((byte)2);
        lcd.setCursor(i,1);
        lcd.write((byte)3);
        delay(50);
        lcd.clear();
      }
    }
    if(distance <= 90.00)
    {
      digitalWrite(6,HIGH);
      digitalWrite(7,HIGH);
      digitalWrite(8,HIGH);
      digitalWrite(13,HIGH);
      lcd.setCursor(2,1);
      lcd.print("WARNING!!");
      delay(200);
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print("Intruder is");
      lcd.setCursor(2,1);
      lcd.print("very close");
      delay(300);
      lcd.clear();
      for (int i = 0; i <= 15; i++) {
        lcd.setCursor(i,0);
        lcd.write((byte)0);
        lcd.setCursor(i,1);
        lcd.write((byte)1);
        delay(50);
        lcd.clear();
      }
    }
  }
  else {
    // Movement has stopped: clear the alarm
    digitalWrite(6,LOW);
    digitalWrite(7,LOW);
    digitalWrite(8,LOW);
    digitalWrite(13,LOW);
    lcd.clear();
  }
}
