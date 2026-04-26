// ================================================================
//  LINE FOLLOWER — DIGITAL PID BUILD
// ================================================================

// ── PINS ─────────────────────────────────────────────────────────
#define ENA 6
#define IN1 9
#define IN2 8
#define ENB 5
#define IN3 7
#define IN4 4

const uint8_t SENSOR_PINS[5] = {11, 10, 12, 13, A0};

// ── PID & SPEED TUNING ───────────────────────────────────────────
const int BASE_SPEED = 160;   

// 🔥 TUNING VARIABLES: Adjust these during track testing
float Kp = 5.0;  // Start here. Increases turn sharpness.
float Ki = 0.0;  // Leave at 0 for now. Helps with steady, long curves.
float Kd = 2.5;  // Start here. Dampens the 'wobble' and prevents overshooting.

int P = 0, I = 0, D = 0;
int lastError = 0;

// ── LAST MOTOR MEMORY ────────────────────────────────────────────
int lastL = 0;
int lastR = 0;

// ================================================================
//  MOTORS
// ================================================================

void setMotors(int L, int R) {
  L = constrain(L, -255, 255);
  R = constrain(R, -255, 255);

  // LEFT
  if (L >= 0) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
  } else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    L = -L;
  }
  analogWrite(ENA, L);

  // RIGHT
  if (R >= 0) {
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else {
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
    R = -R;
  }
  analogWrite(ENB, R);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

// ================================================================
//  SETUP
// ================================================================

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  for (int i = 0; i < 5; i++) {
    pinMode(SENSOR_PINS[i], INPUT);
  }
  
  delay(2000); // 2-second delay to place robot
}

// ================================================================
//  LOOP
// ================================================================

void loop() {
  
  // 1. READ SENSORS AND INVERT LOGIC
  // We use "!" so that 1 = Black Line, 0 = White Background. 
  // This makes the math much easier. (Remove the "!" if your sensors output 1 for Black natively).
  int s1 = !digitalRead(SENSOR_PINS[0]); 
  int s2 = !digitalRead(SENSOR_PINS[1]); 
  int s3 = !digitalRead(SENSOR_PINS[2]); 
  int s4 = !digitalRead(SENSOR_PINS[3]); 
  int s5 = !digitalRead(SENSOR_PINS[4]); 

  // 2. CHECK FOR RECOVERY (NO LINE DETECTED)
  int activeSensors = s1 + s2 + s3 + s4 + s5;
  
  if (activeSensors == 0) {
    setMotors(-80, -80);
      // if (lastL == lastR) {
      //   setMotors(-130, -130); // Straight reverse exception
      // } 
      // else if (lastL > lastR) {
      //   setMotors(140, -140);  // Spin right
      // } 
      // else {
      //   setMotors(-140, 140);  // Spin left
      // }
      return; 
  }

  // 3. CHECK FOR STOP / T-JUNCTION (ALL SENSORS ON LINE)
  if (activeSensors == 5) {
    stopMotors();
    // You can add logic here to cross the gap or stop completely depending on rules
    return;
  }

  // 4. CALCULATE WEIGHTED ERROR
  // Weights: Far Left(-20), Mid Left(-10), Center(0), Mid Right(+10), Far Right(+20)
  int sum = (s1 * -20) + (s2 * -10) + (s3 * 0) + (s4 * 10) + (s5 * 20);
  int error = sum / activeSensors;

  // 5. PID MATH
  P = error;
  I = I + error;
  D = error - lastError;
  lastError = error;

  int correction = (P * Kp) + (I * Ki) + (D * Kd);

  // 6. APPLY TO MOTORS
  int L = BASE_SPEED + correction;
  int R = BASE_SPEED - correction;

  setMotors(L, R);

  // Update memory for recovery logic
  lastL = L;
  lastR = R;
}