#define CLK 10
#define DT 9
#define SW 8

int lastCLK;

void setup() {
  pinMode(CLK, INPUT);
  pinMode(DT, INPUT);
  pinMode(SW, INPUT_PULLUP);

  Serial.begin(9600);
  lastCLK = digitalRead(CLK);
}

void loop() {
  int currentCLK = digitalRead(CLK);

  // ROTATION
  if (currentCLK != lastCLK) {
    if (digitalRead(DT) != currentCLK) {
      Serial.println("RIGHT");
    } else {
      Serial.println("LEFT");
    }
    delay(3);
  }
  lastCLK = currentCLK;

  // BUTTON PRESS
  if (digitalRead(SW) == LOW) {
    Serial.println("SELECT");
    delay(300); // debounce
  }
}