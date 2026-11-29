#include <Adafruit_NeoPixel.h>
#include <ctype.h>
#include <stdlib.h>

// Classic Arduino Nano (ATmega328P). Change LED_COUNT for a strip/ring.
const uint8_t PUMP_PWM_PIN = 3;
const uint8_t PUMP_IN1_PIN = 4;
const uint8_t PUMP_IN2_PIN = 5;
const uint8_t LED_PIN = 10;
const uint16_t LED_COUNT = 10;

Adafruit_NeoPixel leds(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

uint8_t pumpSpeed = 180;
uint8_t brightness = 255;
float flashHz = 30.0f;
uint32_t periodUs = 33333;
uint32_t pulseUs = 1000;
uint32_t nextFlashUs = 0;
uint32_t lightOnUs = 0;
bool strobeEnabled = true;
bool lightOn = false;

char command[32];
uint8_t commandLength = 0;
bool commandOverflow = false;

void lightOff() {
  leds.clear();
  leds.show();
  lightOn = false;
}

void status() {
  Serial.print(F("Pump: "));
  Serial.print(pumpSpeed);
  Serial.print(F(" | Hz: "));
  Serial.print(flashHz, 3);
  Serial.print(F(" | Pulse us: "));
  Serial.print(pulseUs);
  Serial.print(F(" | Brightness: "));
  Serial.print(brightness);
  Serial.print(F(" | Strobe: "));
  Serial.println(strobeEnabled ? F("ON") : F("OFF"));
}

void help() {
  Serial.println(F("p 0..255   pump PWM (0 = stop)"));
  Serial.println(F("f 1..100   flash frequency Hz; decimals allowed"));
  Serial.println(F("w 500..5000 flash duration in microseconds"));
  Serial.println(F("b 0..255   LED brightness"));
  Serial.println(F("l 0|1      strobe off/on"));
  Serial.println(F("x          stop pump and strobe"));
  Serial.println(F("s          status; h = help"));
  Serial.println(F("Send each command with a newline."));
}

void handleCommand() {
  char *text = command;
  while (isspace(*text)) ++text;
  if (!*text) return;
  const char key = tolower(*text++);
  while (isspace(*text)) ++text;

  if ((key == 'h' || key == 's' || key == 'x') && !*text) {
    if (key == 'h') help();
    if (key == 'x') {
      pumpSpeed = 0;
      analogWrite(PUMP_PWM_PIN, 0);
      strobeEnabled = false;
      lightOff();
    }
    status();
    return;
  }

  char *end;
  const float value = strtod(text, &end);
  if (end == text) {
    Serial.println(F("Missing value. Send h for help."));
    return;
  }
  while (isspace(*end)) ++end;
  bool valid = !*end;
  if (valid) {
    switch (key) {
      case 'p':
        valid = value >= 0 && value <= 255;
        if (valid) {
          pumpSpeed = (uint8_t)value;
          analogWrite(PUMP_PWM_PIN, pumpSpeed);
        }
        break;
      case 'f':
        valid = value >= 1 && value <= 100;
        if (valid) {
          flashHz = value;
          periodUs = (uint32_t)(1000000.0f / flashHz + 0.5f);
          nextFlashUs = micros() + periodUs;
        }
        break;
      case 'w':
        valid = value >= 500 && value <= 5000;
        if (valid) pulseUs = (uint32_t)value;
        break;
      case 'b':
        valid = value >= 0 && value <= 255;
        if (valid) brightness = (uint8_t)value;
        break;
      case 'l':
        valid = value == 0 || value == 1;
        if (valid) {
          strobeEnabled = value == 1;
          lightOff();
          nextFlashUs = micros() + periodUs;
        }
        break;
      default:
        valid = false;
    }
  }
  if (!valid) Serial.println(F("Invalid command/range. Send h for help."));
  else status();
}

void readSerial() {
  // Limit work per loop so incoming serial data cannot starve the strobe.
  for (uint8_t count = 0; count < 8 && Serial.available(); ++count) {
    const char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (commandOverflow) Serial.println(F("Command too long."));
      else if (commandLength) {
        command[commandLength] = '\0';
        handleCommand();
      }
      commandLength = 0;
      commandOverflow = false;
    } else if (!commandOverflow) {
      if (commandLength < sizeof(command) - 1) command[commandLength++] = c;
      else commandOverflow = true;
    }
  }
}

void updateStrobe() {
  if (!strobeEnabled) return;
  const uint32_t now = micros();
  if (lightOn) {
    if ((uint32_t)(now - lightOnUs) >= pulseUs) lightOff();
    return;
  }
  if ((int32_t)(now - nextFlashUs) >= 0) {
    nextFlashUs += periodUs;
    // Skip missed flashes instead of producing a burst to catch up.
    if ((int32_t)(now - nextFlashUs) >= 0) nextFlashUs = now + periodUs;
    leds.fill(leds.Color(brightness, brightness, brightness));
    leds.show();
    lightOnUs = micros();
    lightOn = true;
  }
}

void setup() {
  pinMode(PUMP_PWM_PIN, OUTPUT);
  analogWrite(PUMP_PWM_PIN, 0);
  pinMode(PUMP_IN1_PIN, OUTPUT);
  pinMode(PUMP_IN2_PIN, OUTPUT);
  digitalWrite(PUMP_IN1_PIN, HIGH);
  digitalWrite(PUMP_IN2_PIN, LOW);

  leds.begin();
  lightOff();
  Serial.begin(115200);
  help();
  status();
}

void loop() {
  updateStrobe();
  // Avoid serial parsing/printing during a flash to keep its width consistent.
  if (!lightOn) readSerial();
}
