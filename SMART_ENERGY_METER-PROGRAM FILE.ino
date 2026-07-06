#define BLYNK_TEMPLATE_ID "TMPL3F7XaEDHn"
#define BLYNK_TEMPLATE_NAME "Smart Energy meter"
#define BLYNK_AUTH_TOKEN "Rq7QP4_vCuKJq84SSsZgZHxx6CVk_xFF"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// WIFI
char ssid[] = "airtelmodem";
char pass[] = "dinesh123";

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// PINS
#define CURRENT_PIN 34
#define RELAY_PIN 26
#define BUZZER_PIN 27

// VARIABLES
float voltage = 230.0;
float current = 0;
float power = 0;
float prevCurrent = 0;

float zeroOffset = 0;

bool theftDetected = false;
bool overloadDetected = false;

BlynkTimer timer;

void sendToBlynk()
{
  Blynk.virtualWrite(V0, voltage);
  Blynk.virtualWrite(V1, current);
  Blynk.virtualWrite(V2, power);

  if (theftDetected)
    Blynk.virtualWrite(V3, "THEFT");
  else if (overloadDetected)
    Blynk.virtualWrite(V3, "OVERLOAD");
  else
    Blynk.virtualWrite(V3, "NORMAL");
}

void setup()
{
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(21,22);

  // OLED START
  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR))
  {
    Serial.println("OLED Failed");
    while(1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // WIFI + BLYNK
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // SENSOR CALIBRATION
  Serial.println("Calibrating Sensor...");
  delay(2000);

  long sum = 0;
  for(int i=0;i<100;i++)
  {
    sum += analogRead(CURRENT_PIN);
    delay(10);
  }

  zeroOffset = sum / 100.0;

  Serial.print("Zero Offset: ");
  Serial.println(zeroOffset);

  timer.setInterval(2000L, sendToBlynk);
}

void loop()
{
  Blynk.run();
  timer.run();

  int adcValue = analogRead(CURRENT_PIN);

  float diff = adcValue - zeroOffset;

  // ACS712 current calculation
  current = abs(diff) * (3.3 / 4095.0) / 0.185;

  // Power calculation
  power = voltage * current;

  // RESET STATUS
  theftDetected = false;
  overloadDetected = false;

  // THEFT CONDITION (sudden current increase)
  if (abs(current - prevCurrent) > 1.5)
  {
    theftDetected = true;

    digitalWrite(RELAY_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  }

  // OVERLOAD CONDITION
  else if (current >= 5.0)
  {
    overloadDetected = true;

    digitalWrite(RELAY_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  }

  // NORMAL
  else
  {
    digitalWrite(RELAY_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // SERIAL OUTPUT
  Serial.print("Voltage: ");
  Serial.print(voltage);
  Serial.print(" V | Current: ");
  Serial.print(current);
  Serial.print(" A | Power: ");
  Serial.print(power);
  Serial.print(" W | ");

  if (theftDetected)
    Serial.println("THEFT DETECTED");
  else if (overloadDetected)
    Serial.println("OVERLOAD");
  else
    Serial.println("NORMAL");

  // OLED DISPLAY
  display.clearDisplay();

  display.setCursor(0,0);
  display.print("Voltage: ");
  display.print(voltage);
  display.println(" V");

  display.setCursor(0,12);
  display.print("Current: ");
  display.print(current,2);
  display.println(" A");

  display.setCursor(0,24);
  display.print("Power: ");
  display.print(power);
  display.println(" W");

  display.setCursor(0,36);
  display.print("Relay: ");
  display.println(digitalRead(RELAY_PIN) ? "OFF" : "ON");

  display.setCursor(0,48);

  if (theftDetected)
    display.println("THEFT ALERT!");
  else if (overloadDetected)
    display.println("OVERLOAD!");
  else
    display.println("NORMAL");

  display.display();

  prevCurrent = current;

  delay(500);
}