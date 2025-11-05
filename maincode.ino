/********************************************************************
  AUTONOMOUS GARBAGE COLLECTOR ROBOT
  Components:
   - Arduino UNO (Main controller for movement)
   - ESP32-CAM (Trash detection using trained ML model)
   - HC-SR04 Ultrasonic Sensor (Obstacle detection)
   - L298N Motor Driver (4WD motor control)
   - SG90/MG90S Servo (Scoop mechanism)
   - Power: Battery pack for motors, Power bank/5V for Arduino & ESP32

  Working:
   - Robot moves forward by default
   - Ultrasonic detects obstacles
   - ESP32-CAM detects trash
   - If obstacle → turn and continue
   - If trash → push forward till wall → scoop → continue

********************************************************************/

#include <Servo.h>

// === Pin Definitions ===
#define IN1 7
#define IN2 6
#define IN3 9
#define IN4 8
#define SERVO_PIN 3
#define TRIG_PIN 10
#define ECHO_PIN 11

// === Variables ===
Servo scoopServo;
long duration;
int distance;
int trashDetected = 0;   // 0 = none, 1 = trash
int obstacleThreshold = 20; // cm distance threshold for obstacle

// === Setup ===
void setup() {
  Serial.begin(9600); // Communication with ESP32-CAM (trash detection)
  Serial.println("Autonomous Garbage Collector Robot Starting...");

  // Motor setup
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Sensor setup
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Servo setup
  scoopServo.attach(SERVO_PIN);
  scoopServo.write(0); // Scoop down

  // Wait for power to stabilize
  delay(5000);
  Serial.println("Ready to roll!");
}

// === Main Loop ===
void loop() {
  // 1. Read ultrasonic sensor
  distance = getDistance();

  // 2. Check if ESP32-CAM sent a "trash detected" signal
  if (Serial.available() > 0) {
    String msg = Serial.readStringUntil('\n');
    msg.trim();
    if (msg == "TRASH") {
      trashDetected = 1;
      Serial.println("Trash detected signal received!");
    }
  }

  // 3. Behavior logic
  if (trashDetected == 1) {
    handleTrashSequence();
    trashDetected = 0; // reset
  } 
  else if (distance > 0 && distance < obstacleThreshold) {
    handleObstacle();
  } 
  else {
    moveForward();
  }

  delay(100);
}

// === Function Definitions ===

// Measure distance from ultrasonic
int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH);
  int dist = duration * 0.034 / 2;
  return dist;
}

// Move forward
void moveForward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  Serial.println("Moving forward...");
}

// Stop motors
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

// Turn to avoid obstacle
void handleObstacle() {
  Serial.println("Obstacle detected! Turning...");
  stopMotors();
  delay(300);

  // Turn right for a short while
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  delay(800);

  stopMotors();
  delay(200);
}

// Handle trash detection: push → scoop
void handleTrashSequence() {
  Serial.println("Starting trash collection sequence...");
  stopMotors();
  delay(500);

  // Push towards trash for a short distance
  Serial.println("Pushing towards trash...");
  moveForward();
  delay(2500); // move close to trash
  stopMotors();
  delay(500);

  // Lift scoop
  Serial.println("Scooping...");
  for (int pos = 0; pos <= 180; pos += 3) {
    scoopServo.write(pos);
    delay(20);
  }

  delay(1000); // hold
  Serial.println("Scoop done, reversing slightly...");

  // Reverse back
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  delay(2000);

  // Lower scoop
  for (int pos = 180; pos >= 0; pos -= 3) {
    scoopServo.write(pos);
    delay(20);
  }

  stopMotors();
  delay(500);
  Serial.println("Trash collection complete.");
}
