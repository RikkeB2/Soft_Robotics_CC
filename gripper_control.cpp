
#include "gripper_control.h"
#include <Servo.h>

// ========================================
// INTERNAL SYSTEM STATE
// ========================================

static Servo microServo;

// Servo state
static int servoPosition = SERVO_INITIAL;
static int servoTarget = SERVO_INITIAL;

// Timing
static unsigned long lastServoUpdate = 0;
static unsigned long lastCommandTime = 0;
static unsigned long commandCompletionTime = 0;

static bool commandSequenceComplete = true;

// ========================================
// SYSTEM INITIALISATION
// ========================================

void initialiseGripper() {

    // Initialise servo
    microServo.attach(SERVO_PIN);
    microServo.write(SERVO_INITIAL);

    servoPosition = SERVO_INITIAL;
    servoTarget = SERVO_INITIAL;

    lastServoUpdate = millis();
    commandSequenceComplete = true;
}

// ========================================
// SERVO CONTROL
// ========================================

void setGripperPosition(int angle) {

    servoTarget = constrain(
        angle,
        SERVO_MIN,
        SERVO_MAX
    );

    lastCommandTime = millis();
    lastServoUpdate = lastCommandTime;

    commandSequenceComplete =
        (servoPosition == servoTarget);

    if (commandSequenceComplete) {
        commandCompletionTime = lastCommandTime;
    }
}

void moveServoForward() {
    setGripperPosition(servoPosition + SERVO_STEP);
}

void moveServoBackward() {
    setGripperPosition(servoPosition - SERVO_STEP);
}

void stopServo() {

    servoTarget = servoPosition;
    commandSequenceComplete = true;
    commandCompletionTime = millis();
}

// ========================================
// NON-BLOCKING SERVO UPDATE
// ========================================

void updateGripper() {

    if (commandSequenceComplete) {
        return;
    }

    unsigned long currentTime = millis();

    if (currentTime - lastServoUpdate
        < SERVO_INTERVAL_MS) {
        return;
    }

    lastServoUpdate = currentTime;

    // Incremental servo movement
    if (servoPosition < servoTarget) {
        servoPosition++;
        microServo.write(servoPosition);
    }
    else if (servoPosition > servoTarget) {
        servoPosition--;
        microServo.write(servoPosition);
    }

    // Record final position command
    if (servoPosition == servoTarget) {

        commandSequenceComplete = true;
        commandCompletionTime = millis();
    }
}

// ========================================
// EXPERIMENTAL DATA
// ========================================

int getCommandedPosition() {
    return servoPosition;
}

int getTargetPosition() {
    return servoTarget;
}

bool isCommandSequenceComplete() {
    return commandSequenceComplete;
}

unsigned long getLastCommandTime() {
    return lastCommandTime;
}

unsigned long getCommandCompletionTime() {
    return commandCompletionTime;
}
