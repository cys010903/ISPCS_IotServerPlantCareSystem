int pin_MOTOR_N = 5;
int pin_MOTOR_P = 6;
int pin_MOTOR_EN = 7;

void motorStop(){ digitalWrite(pin_MOTOR_EN, LOW); digitalWrite(pin_MOTOR_N, LOW); digitalWrite(pin_MOTOR_P, LOW); }
void motorRun(){ digitalWrite(pin_MOTOR_N, LOW); digitalWrite(pin_MOTOR_P, HIGH); digitalWrite(pin_MOTOR_EN, HIGH); }

void setup() {
  Serial.begin(9600);
  pinMode(pin_MOTOR_N, OUTPUT);
  pinMode(pin_MOTOR_P, OUTPUT);
  pinMode(pin_MOTOR_EN, OUTPUT);
  motorStop();
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.startsWith("WATER ")) {
      int sec = line.substring(6).toInt();
      if (sec > 0) { motorRun(); delay(sec * 1000); motorStop(); Serial.println("OK"); }
      else Serial.println("FAIL");
    }
  }
}
