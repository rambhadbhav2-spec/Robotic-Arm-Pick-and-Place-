#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Calibrate if any servo buzzes at the ends or stops short of 180°
#define SERVOMIN  150 // ~0 degrees
#define SERVOMAX  550 // ~180 degrees
#define SERVO_FREQ 50

const int NUM_SERVOS = 5;
const int MAX_STEP = 5;            // Max degrees moved per loop (lower = slower)
const int LOOP_DELAY_MS = 10;      // Delay per loop in ms (higher = slower)
const int CH2_JOY_MIN = 300;       // Lower joystick limit for channel 2
const int CH2_JOY_MAX = 665;       // Upper joystick limit for channel 2

// PCA9685 Servo Channels (0..4)
const uint8_t SERVO_CHANNELS[NUM_SERVOS] = {
  0, // Servo 1 (J1 X)
  1, // Servo 2 (J1 Y)
  2, // Servo 3 (J2 X) -> default 90°, bounded to joystick range 300..665 (~52°..117°)
  3, // Servo 4 (J2 Y)
  4  // Servo 5 (J1 SW -> 0°, J2 SW -> 180°, default 90°)
};

// Joystick Analog Pins for Servos 0..3 (A4 & A5 kept free for I2C)
const int JOY_PINS[4] = {
  A0, // J1 X
  A1, // J1 Y
  A2, // J2 X
  A3  // J2 Y
};

// Joystick Switch (SW) pins connected to GND when pressed
const int JOY1_SW_PIN = 2; // Digital pin 2 -> Servo 5 to 0°
const int JOY2_SW_PIN = 3; // Digital pin 3 -> Servo 5 to 180°

// Track current angle for each servo
float currentAngles[NUM_SERVOS] = {90, 90, 90, 90, 90};

void setup() {
  Serial.begin(9600);

  pinMode(JOY1_SW_PIN, INPUT_PULLUP);
  pinMode(JOY2_SW_PIN, INPUT_PULLUP);

  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);
  delay(10);

  // Move all servos to 90° center position on startup
  for (int i = 0; i < NUM_SERVOS; i++) {
    int pulse = map(90, 0, 180, SERVOMIN, SERVOMAX);
    pwm.setPWM(SERVO_CHANNELS[i], 0, pulse);
  }
}

void stepServoToTarget(int index, int targetAngle) {
  if (currentAngles[index] < targetAngle) {
    currentAngles[index] += MAX_STEP;
    if (currentAngles[index] > targetAngle) {
      currentAngles[index] = targetAngle;
    }
  } else if (currentAngles[index] > targetAngle) {
    currentAngles[index] -= MAX_STEP;
    if (currentAngles[index] < targetAngle) {
      currentAngles[index] = targetAngle;
    }
  } 

  int pulse = map((int)currentAngles[index], 0, 180, SERVOMIN, SERVOMAX);
  pwm.setPWM(SERVO_CHANNELS[index], 0, pulse);
}

void updateAnalogServo(int index, int joyValue) {
  int targetAngle;

  // Center deadzone (490 to 535) keeps default 90° position
  if (joyValue >= 490 && joyValue <= 535) {
    targetAngle = 90;
  } else {
    // For channel 2, clamp joystick reading between CH2_JOY_MIN (300) and CH2_JOY_MAX (665)
    if (index == 2) {
      if (joyValue < CH2_JOY_MIN) {
        joyValue = CH2_JOY_MIN;
      } else if (joyValue > CH2_JOY_MAX) {
        joyValue = CH2_JOY_MAX;
      }
    }
    targetAngle = map(joyValue, 0, 1023, 0, 180);
  }

  stepServoToTarget(index, targetAngle);
}

void loop() {
  // Read Joysticks 1 and 2 analog axes
  int j1X = analogRead(JOY_PINS[0]);
  int j1Y = analogRead(JOY_PINS[1]);
  int j2X = analogRead(JOY_PINS[2]);
  int j2Y = analogRead(JOY_PINS[3]);

  updateAnalogServo(0, j1X);
  updateAnalogServo(1, j1Y);
  updateAnalogServo(2, j2X);
  updateAnalogServo(3, j2Y);

  // Read joystick push buttons (LOW = pressed with INPUT_PULLUP)
  bool j1Pressed = (digitalRead(JOY1_SW_PIN) == LOW);
  bool j2Pressed = (digitalRead(JOY2_SW_PIN) == LOW);

  int servo5Target = 90; // Default angle
  if (j1Pressed && !j2Pressed) {
    servo5Target = 0;
  } else if (j2Pressed && !j1Pressed) {
    servo5Target = 180;
  }

  stepServoToTarget(4, servo5Target);

  Serial.print("J1 (X,Y,SW): ");
  Serial.print(j1X); Serial.print(", "); Serial.print(j1Y); Serial.print(", "); Serial.print(j1Pressed ? "DOWN" : "UP");
  Serial.print(" | J2 (X,Y,SW): ");
  Serial.print(j2X); Serial.print(", "); Serial.print(j2Y); Serial.print(", "); Serial.println(j2Pressed ? "DOWN" : "UP");

  delay(LOOP_DELAY_MS);
}