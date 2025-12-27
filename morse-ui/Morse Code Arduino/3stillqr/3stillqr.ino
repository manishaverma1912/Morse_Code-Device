#include <Adafruit_NeoPixel.h>

/* ===== PINS ===== */
#define CLK       10
#define DT        9
#define SW        8
#define NEXT_BTN  6
#define DOT_BTN   12
#define DASH_BTN  11
#define BUZZER    7
#define LED_PIN   5
#define LED_COUNT 200

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
int lastCLK;

/* ===== SETUP ===== */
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
  strip.setBrightness(80);
  strip.clear();
  strip.show();

  lastCLK = digitalRead(CLK);
}

/* ===== LED HELPERS ===== */
void fillStrip(uint32_t c) {
  for (int i = 0; i < LED_COUNT; i++)
    strip.setPixelColor(i, c);
  strip.show();
}

void blinkStrip(uint32_t c, int ms) {
  fillStrip(c);
  delay(ms);
  strip.clear();
  strip.show();
}

/* ===== LOOP ===== */
void loop() {

  /* ROTARY */
  int clk = digitalRead(CLK);
  if (clk != lastCLK) {
    Serial.println(digitalRead(DT) != clk ? "RIGHT" : "LEFT");
    delay(2);
  }
  lastCLK = clk;

  /* BUTTONS */
  if (!digitalRead(SW))       { Serial.println("SELECT"); delay(250); }
  if (!digitalRead(NEXT_BTN)) { Serial.println("NEXT");   delay(300); }
  if (!digitalRead(DOT_BTN))  { Serial.println("DOT");    delay(180); }
  if (!digitalRead(DASH_BTN)) { Serial.println("DASH");   delay(180); }

  /* FROM JS */
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    // 🟡 Correct DOT / DASH
    if (cmd == "CORRECT") {
      tone(BUZZER, 3500, 120);
      blinkStrip(strip.Color(255, 200, 0), 120); // YELLOW
    }

    // 🔴 Wrong input
    if (cmd == "WRONG") {
      tone(BUZZER, 1200, 600);
      fillStrip(strip.Color(255, 0, 0)); // RED
    }

    // 🔵 Success
    if (cmd == "SUCCESS") {
      tone(BUZZER, 3000, 800);
      fillStrip(strip.Color(0, 0, 255)); // BLUE
    }

    // 🔄 Reset
    if (cmd == "RESET_LED") {
      strip.clear();
      strip.show();
    }
  }
}
