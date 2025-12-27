#include <Adafruit_NeoPixel.h>

/* ================= PINS ================= */
#define CLK       10
#define DT        9
#define SW        8
#define NEXT_BTN  6
#define DOT_BTN   12
#define DASH_BTN  11

#define BUZZER    7
#define LED_PIN   5
#define LED_COUNT 50

/* ================= OBJECTS ================= */
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

/* ================= STATE ================= */
int lastCLK;
int ledIndex = 0;

bool rainbowMode = false;
unsigned long rainbowTimer = 0;
int rainbowOffset = 0;

/* ================= SETUP ================= */
void setup() {
  pinMode(CLK, INPUT);
  pinMode(DT, INPUT);
  pinMode(SW, INPUT_PULLUP);

  pinMode(NEXT_BTN, INPUT_PULLUP);
  pinMode(DOT_BTN, INPUT_PULLUP);
  pinMode(DASH_BTN, INPUT_PULLUP);

  pinMode(BUZZER, OUTPUT);

  Serial.begin(9600);

  strip.begin();
  strip.clear();
  strip.setBrightness(80);   // FULL visible brightness
  strip.show();

  lastCLK = digitalRead(CLK);
}

/* ================= LED UTIL ================= */
uint32_t wheel(byte pos) {
  pos = 255 - pos;
  if (pos < 85) return strip.Color(255 - pos * 3, 0, pos * 3);
  if (pos < 170) { pos -= 85; return strip.Color(0, pos * 3, 255 - pos * 3); }
  pos -= 170;
  return strip.Color(pos * 3, 255 - pos * 3, 0);
}

void resetRail() {
  rainbowMode = false;
  strip.clear();
  strip.show();
  ledIndex = 0;
}

/* ================= LOOP ================= */
void loop() {

  /* ===== RAINBOW MODE ===== */
  if (rainbowMode && millis() - rainbowTimer > 40) {
    rainbowTimer = millis();
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, wheel(i + rainbowOffset));
    }
    strip.show();
    rainbowOffset++;
  }

  /* ===== ROTARY ENCODER ===== */
  int clk = digitalRead(CLK);
  if (clk != lastCLK) {
    Serial.println(digitalRead(DT) != clk ? "RIGHT" : "LEFT");
    delay(2);
  }
  lastCLK = clk;

  /* ===== BUTTONS ===== */
  if (!digitalRead(SW))       { Serial.println("SELECT"); delay(250); }
  if (!digitalRead(NEXT_BTN)) { Serial.println("NEXT");   delay(300); }
  if (!digitalRead(DOT_BTN))  { Serial.println("DOT");    delay(180); }
  if (!digitalRead(DASH_BTN)) { Serial.println("DASH");   delay(180); }

  /* ===== SERIAL FROM JS ===== */
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    /* ===== DOT : RED + SHORT BEEP ===== */
    if (cmd == "BEEP_DOT") {
      if (ledIndex >= LED_COUNT) ledIndex = LED_COUNT - 1;

      strip.setPixelColor(ledIndex, strip.Color(255, 0, 0));
      strip.show();

      tone(BUZZER, 4000);   // HIGH & LOUD
      delay(120);
      noTone(BUZZER);

      strip.setPixelColor(ledIndex, 0); // OFF after sound
      strip.show();

      ledIndex++;
    }

    /* ===== DASH : GREEN + LONG BEEP ===== */
    if (cmd == "BEEP_DASH") {
      if (ledIndex >= LED_COUNT) ledIndex = LED_COUNT - 1;

      strip.setPixelColor(ledIndex, strip.Color(0, 255, 0));
      strip.show();

      tone(BUZZER, 2500);   // LOWER, POWERFUL
      delay(360);
      noTone(BUZZER);

      strip.setPixelColor(ledIndex, 0); // OFF after sound
      strip.show();

      ledIndex++;
    }

    /* ===== CONTROL COMMANDS ===== */
    if (cmd == "RESET_LED") {
      resetRail();
    }

    if (cmd == "START_RAINBOW") {
      rainbowMode = true;
    }

    if (cmd == "STOP_RAINBOW") {
      rainbowMode = false;
      strip.clear();
      strip.show();
    }
  }
}
