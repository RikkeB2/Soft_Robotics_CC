
#ifndef GRIPPER_CONTROL_H
#define GRIPPER_CONTROL_H

#include <Arduino.h>

// ========================================
// HARDWARE CONFIGURATION
// ========================================

// FS90 servo
constexpr int SERVO_PIN = A0;

// Servo configuration
constexpr int SERVO_MIN = 0;
constexpr int SERVO_MAX = 180;
constexpr int SERVO_INITIAL = 90;
constexpr int SERVO_STEP = 90;

constexpr unsigned long SERVO_INTERVAL_MS = 20;

// ========================================
// SYSTEM INITIALISATION
// ========================================

void initialiseGripper();
void updateGripper();

// ========================================
// SERVO CONTROL
// ========================================

void setGripperPosition(int angle);
void moveServoForward();
void moveServoBackward();
void stopServo();

// ========================================
// EXPERIMENTAL DATA
// ========================================

int getCommandedPosition();
int getTargetPosition();

bool isCommandSequenceComplete();

unsigned long getLastCommandTime();
unsigned long getCommandCompletionTime();

#endif
