#include <util/atomic.h>

// ================= COLOR SENSOR =================
#define S0 4
#define S1 5
#define S2 8
#define S3 12
#define OUT 13

int R, G;

// ================= LED =================
#define LedRed    A2
#define LedGreen  A0

// ================= MOTOR =================
#define ENCA 2
#define ENCB 3
#define PWM 6
#define IN1 7
#define IN2 11

volatile long posi = 0;

float prevPos = 0;
float velocity = 0;

float targetSpeed    = 0;     // هتبدأ من صفر
float maxSpeed       = 120;   // أقصى سرعة
float acceleration   = 0.5;   // بيزيد كل Loop
float decelDistance  = 400;   // Pulses قبل النهاية يبدأ يبطأ
float eprev = 0;
float eintegral = 0;

long prevT = 0;

// ================= IR SENSOR =================
#define IR_PIN A1

// ================= ENCODER TARGET =================
// GA25-370: 11 PPR × 34 = 374 PPR
// محيط البكرة = π × 38mm = 119.4mm
// Pulses لـ 27cm = (270 ÷ 119.4) × 374 = 845
#define TARGET_PULSES 1470

// ================= SERVO =================
const int servo1Pin = 9;
const int servo2Pin = 10;

// ================= SYSTEM STATE =================
enum State { WAIT_IR, RUN, STOP_GREEN, STOP_RED, SERVO1, SERVO2 };
State state = WAIT_IR;

// اللون المحفوظ لما الـ IR يحس
String detectedColor = "NONE";

// ================= SETUP =================
void setup() {

  Serial.begin(9600);

  // ===== Color Sensor =====
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);
  pinMode(OUT, INPUT);

  digitalWrite(S0, HIGH);
  digitalWrite(S1, LOW);

  // ===== LEDs =====
  pinMode(LedRed, OUTPUT);
  pinMode(LedGreen, OUTPUT);

  digitalWrite(LedRed, LOW);
  digitalWrite(LedGreen, LOW);

  // ===== Motor =====
  pinMode(ENCA, INPUT);
  pinMode(ENCB, INPUT);

  pinMode(PWM, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(ENCA), readEncoder, RISING);

  // ===== IR =====
  pinMode(IR_PIN, INPUT);

  // ===== Servo =====
  pinMode(servo1Pin, OUTPUT);
  pinMode(servo2Pin, OUTPUT);

  resetServos();
  setMotor(0, 0);
}

// ================= LOOP =================
void loop() {

  handleState();

  Serial.print("R: ");      Serial.print(R);
  Serial.print("  G: ");    Serial.print(G);
  Serial.print("  Color: "); Serial.print(detectedColor);
  Serial.print("  State: "); Serial.print(state);
  Serial.print("  Pos: ");
  long p;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { p = posi; }
  Serial.print(p);
  Serial.print("  Vel: ");  Serial.println(velocity);
}

// ================= STATE MACHINE =================
void handleState() {

  // ─────────────────────────────
  // WAIT_IR: واقف لحد ما IR يحس
  // ─────────────────────────────
  if (state == WAIT_IR) {

    setMotor(0, 0);

    if (digitalRead(IR_PIN) == LOW) {
      delay(80); // Debounce
      if (digitalRead(IR_PIN) == LOW) {

        // حاول تقرأ اللون لحد ما تلاقيه
        int attempts = 0;
        while (attempts < 5) {   // أقصى 5 محاولات
          
          readColor();
          
          if (detectedColor != "NONE") {
            // لقى لون → استنى 3 ثواني وابدأ
            delay(3000);
            break;
          }
          
          // مقراش → استنى ثانيتين وحاول تاني
          delay(2000);
          attempts++;
        }

        // لو بعد 5 محاولات مقراش لون، ارجع للبداية
        if (detectedColor == "NONE") {
          return;
        }

        // صفّر الـ Encoder وابدأ
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
          posi = 0;
        }
        prevPos   = 0;
        eprev     = 0;
        eintegral = 0;
        prevT     = micros();

        state = RUN;
      }
    }
  }
  // ─────────────────────────────
  // RUN: السير شغال بـ PID لحد 845 Pulse
  // ─────────────────────────────
  else if (state == RUN) {

    long currPos;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      currPos = posi;
    }

    if (currPos >= TARGET_PULSES) {
      // وصل → وقف
      targetSpeed = 0;
      setMotor(0, 0);
      delay(150);

      if (detectedColor == "RED") {
        state = STOP_RED;
      } else if (detectedColor == "GREEN") {
        state = STOP_GREEN;
      } else {
        state = WAIT_IR;
      }

    } else {

      long remaining = TARGET_PULSES - currPos;

      // Acceleration في البداية
      if (currPos < 300 && targetSpeed < maxSpeed) {
        targetSpeed += acceleration;
        if (targetSpeed > maxSpeed) targetSpeed = maxSpeed;
      }

      // Deceleration قرب النهاية
      if (remaining < decelDistance) {
        float ratio = (float)remaining / decelDistance;
        targetSpeed = max(20.0, maxSpeed * ratio);
      }

      updatePID();
    }
  }

  // ─────────────────────────────
  // STOP_RED / STOP_GREEN
  // ─────────────────────────────
  else if (state == STOP_RED) {
    state = SERVO2;
  }

  else if (state == STOP_GREEN) {
    state = SERVO1;
  }

  // ─────────────────────────────
  // SERVO1: أخضر → يمين
  // ─────────────────────────────
  else if (state == SERVO1) {

    // اقفل الجريبر
    servoZero(servo1Pin);
    delay(1000);

    // لف يمين
    servoPlus75(servo2Pin);
    delay(1000);

    // افتح وارمي
    servoPlus75(servo1Pin);
    delay(1000);

    // ارجع للبداية
    resetServos();

    digitalWrite(LedRed,   LOW);
    digitalWrite(LedGreen, LOW);

    detectedColor = "NONE";
    state = WAIT_IR;
  }

  // ─────────────────────────────
  // SERVO2: أحمر → يسار
  // ─────────────────────────────
  else if (state == SERVO2) {

    // اقفل الجريبر
    servoZero(servo1Pin);
    delay(1000);

    // لف شمال
    servoMinus90(servo2Pin);
    delay(1000);

    // افتح وارمي
    servoPlus75(servo1Pin);
    delay(1000);

    // ارجع للبداية
    resetServos();

    digitalWrite(LedRed,   LOW);
    digitalWrite(LedGreen, LOW);

    detectedColor = "NONE";
    state = WAIT_IR;
  }
}

// ================= COLOR DETECTION =================
void readColor() {

  digitalWrite(LedRed,   LOW);
  digitalWrite(LedGreen, LOW);

  // ===== RED =====
  digitalWrite(S2, LOW);
  digitalWrite(S3, LOW);
  R = pulseIn(OUT, LOW, 20000);
  delay(20);

  // ===== GREEN =====
  digitalWrite(S2, HIGH);
  digitalWrite(S3, HIGH);
  G = pulseIn(OUT, LOW, 20000);
  delay(20);

  // ===== RED DETECT =====
  if (R > 30 && R < 65 &&
      G > 50 && G < 150) {

    digitalWrite(LedRed, HIGH);
    detectedColor = "RED";
  }

  // ===== GREEN DETECT =====
  else if (R > 30 && R < 100 &&
           G > 30  && G < 100) {

    digitalWrite(LedGreen, HIGH);
    detectedColor = "GREEN";
  }

  else {
    detectedColor = "NONE";
  }
}

// ================= PID MOTOR =================
void updatePID() {

  long currT = micros();
  float deltaT = ((float)(currT - prevT)) / 1.0e6;
  if (deltaT <= 0) return;
  prevT = currT;

  float currPos;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    currPos = posi;
  }

  velocity = (currPos - prevPos) / deltaT;
  prevPos  = currPos;

  float e    = targetSpeed - abs(velocity);
  float kp   = 1.2;
  float kd   = 0.02;
  float ki   = 0;
  float dedt = (e - eprev) / deltaT;

  eintegral = eintegral + e * deltaT;

  float u   = kp * e + kd * dedt + ki * eintegral;
  int   pwr = constrain(abs(u), 0, 255);

  setMotor(1, pwr);
  eprev = e;
}

// ================= MOTOR =================
void setMotor(int dir, int pwmVal) {

  analogWrite(PWM, pwmVal);

  if (dir == 1) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
  }
}

// ================= ENCODER =================
void readEncoder() {

  int b = digitalRead(ENCB);
  if (b > 0) posi++;
  else        posi--;
}

// ================= SERVO =================
void servoWrite(int pin, int pulseWidth) {

  for (int i = 0; i < 40; i++) {
    digitalWrite(pin, HIGH);
    delayMicroseconds(pulseWidth);
    digitalWrite(pin, LOW);
    delayMicroseconds(20000 - pulseWidth);
  }
}

void servoMinus90(int pin) { servoWrite(pin, 500);  }
void servoZero(int pin)    { servoWrite(pin, 1500); }
void servoPlus75(int pin)  { servoWrite(pin, 2500); }

void resetServos() {
  servoPlus75(servo1Pin);  // الجريبر مفتوح
  servoZero(servo2Pin);    // الذراع في المنتصف
  delay(500);
}