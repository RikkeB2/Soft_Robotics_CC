
#include "experimental_testing.h"
#include "gripper_control.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ========================================
// SERIAL INPUT HELPERS
// ========================================

static void readInput(
    char *input,
    size_t capacity,
    const __FlashStringHelper *prompt
) {

    while (true) {

        Serial.println(prompt);

        size_t length = 0;
        bool tooLong = false;

        while (true) {

            updateGripper();

            if (!Serial.available()) {
                continue;
            }

            char c = Serial.read();

            if (c == '\r') {
                continue;
            }

            if (c == '\n') {

                if (tooLong) {
                    Serial.println(F("Input too long; try again."));
                    break;
                }

                size_t start = 0;

                while (start < length &&
                       (input[start] == ' ' || input[start] == '\t')) {
                    start++;
                }

                while (length > start &&
                       (input[length - 1] == ' ' ||
                        input[length - 1] == '\t')) {
                    length--;
                }

                length -= start;
                memmove(input, input + start, length);
                input[length] = '\0';
                return;
            }

            if (length + 1 < capacity) {
                input[length++] = c;
            }
            else {
                tooLong = true;
            }
        }
    }
}

static float readFloat(const __FlashStringHelper *prompt) {

    while (true) {

        char input[24];
        readInput(input, sizeof(input), prompt);

        // Missing measurement
        if (input[0] == '\0') {
            return NAN;
        }

        char *end;
        float value = strtod(input, &end);

        if (*end == '\0' &&
            isfinite(value) &&
            value >= 0) {
            return value;
        }

        Serial.println(F("Enter a valid non-negative number."));
    }
}

static int readInt(
    const __FlashStringHelper *prompt,
    int minimum,
    int maximum
) {

    while (true) {

        char input[24];
        readInput(input, sizeof(input), prompt);

        if (input[0] == '\0') {
            continue;
        }

        char *end;
        long value = strtol(input, &end, 10);

        if (*end == '\0' &&
            value >= minimum &&
            value <= maximum) {
            return (int)value;
        }

        Serial.println(F("Invalid value. Try again."));
    }
}

static bool readBool(const __FlashStringHelper *prompt) {

    while (true) {

        char input[8];
        readInput(input, sizeof(input), prompt);

        if (input[0] == 'y' || input[0] == 'Y' ||
            input[0] == '1') {
            return true;
        }

        if (input[0] == 'n' || input[0] == 'N' ||
            input[0] == '0') {
            return false;
        }

        Serial.println(F("Enter y or n."));
    }
}

// ========================================
// MOVEMENT HELPERS
// ========================================

static void waitForServo() {

    while (!isCommandSequenceComplete()) {
        updateGripper();
        delay(1);
    }
}

static void moveToPosition(int angle) {

    setGripperPosition(angle);
    waitForServo();
}

static void releaseObject(int openAngle) {
    moveToPosition(openAngle);
}

// ========================================
// CSV OUTPUT HELPERS
// ========================================

static void printCSVString(const char *value) {

    Serial.print('"');

    for (unsigned int i = 0; value[i] != '\0'; i++) {

        if (value[i] == '"') {
            Serial.print('"');
        }

        Serial.print(value[i]);
    }

    Serial.print('"');
}

static void printCSVFloat(float value) {

    if (!isnan(value)) {
        Serial.print(value, 3);
    }
}

static void printCSVBool(bool value) {
    Serial.print(value ? 1 : 0);
}

// ========================================
// GRASP TEST CSV HEADER
// ========================================

void printGraspTestHeader() {

    Serial.println(
        F("object_id,"
          "object_class,"
          "trial_number,"
          "object_mass_g,"
          "lifting_height_mm,"
          "transport_distance_mm,"
          "initial_servo_angle_deg,"
          "target_servo_angle_deg,"
          "vacuum_used,"
          "vacuum_activation_duration_ms,"
          "command_duration_ms,"
          "response_time_s,"
          "cycle_duration_s,"
          "grasp_success,"
          "slip_observed,"
          "deformation_observed,"
          "damage_observed,"
          "failure_mode,"
          "notes")
    );
}

// ========================================
// GRASP TEST CSV RESULT
// ========================================

void printGraspTestResult(
    const GraspTestResult &result
) {

    printCSVString(result.objectID);
    Serial.print(',');

    printCSVString(result.objectClass);
    Serial.print(',');

    Serial.print(result.trialNumber);
    Serial.print(',');

    printCSVFloat(result.objectMassG);
    Serial.print(',');

    printCSVFloat(result.liftingHeightMM);
    Serial.print(',');

    printCSVFloat(result.transportDistanceMM);
    Serial.print(',');

    Serial.print(result.initialServoAngle);
    Serial.print(',');

    Serial.print(result.targetServoAngle);
    Serial.print(',');

    printCSVBool(result.vacuumUsed);
    Serial.print(',');

    Serial.print(result.vacuumActivationTimeMS);
    Serial.print(',');

    Serial.print(result.commandDurationMS);
    Serial.print(',');

    printCSVFloat(result.responseTimeS);
    Serial.print(',');

    printCSVFloat(result.cycleDurationS);
    Serial.print(',');

    printCSVBool(result.graspSuccess);
    Serial.print(',');

    printCSVBool(result.slipObserved);
    Serial.print(',');

    printCSVBool(result.deformationObserved);
    Serial.print(',');

    printCSVBool(result.damageObserved);
    Serial.print(',');

    printCSVString(result.failureMode);
    Serial.print(',');

    printCSVString(result.notes);
    Serial.println();
}

// ========================================
// EXPERIMENT 1: GRASP AND REPEATABILITY
// ========================================

void runGraspTest() {

    Serial.println();
    Serial.println(F("=============================="));
    Serial.println(F("GRASP AND REPEATABILITY TEST"));
    Serial.println(F("=============================="));

    GraspTestResult result{};

    // Object information
    readInput(
        result.objectID,
        sizeof(result.objectID),
        F("Enter object ID:")
    );

    readInput(
        result.objectClass,
        sizeof(result.objectClass),
        F("Enter object class:")
    );

    result.objectMassG = readFloat(
        F("Enter object mass (g):")
    );

    result.liftingHeightMM = readFloat(
        F("Enter planned lifting height (mm):")
    );

    result.transportDistanceMM = readFloat(
        F("Enter planned transport distance (mm):")
    );

    // Experimental settings
    int trials = readInt(
        F("Enter number of trials (minimum 5):"),
        MIN_TRIALS,
        100
    );

    int openAngle = readInt(
        F("Enter calibrated open servo angle:"),
        SERVO_MIN,
        SERVO_MAX
    );

    int closeAngle = readInt(
        F("Enter calibrated grasp servo angle:"),
        SERVO_MIN,
        SERVO_MAX
    );

    result.vacuumUsed = false;
    result.vacuumActivationTimeMS = 0;

    Serial.println(F("CSV_HEADER_GRASP"));
    printGraspTestHeader();

    // ====================================
    // REPEATED TRIALS
    // ====================================

    for (int trial = 1; trial <= trials; trial++) {

        result.trialNumber = trial;

        Serial.println();
        Serial.print(F("Trial "));
        Serial.print(trial);
        Serial.print(F(" of "));
        Serial.println(trials);

        // Prepare gripper
        moveToPosition(openAngle);

        readInput(
            result.notes,
            sizeof(result.notes),
            F("Position object and start video "
              "recording. Press ENTER when ready.")
        );

        result.initialServoAngle =
            getCommandedPosition();

        result.targetServoAngle = closeAngle;

        // Close gripper
        Serial.println(F("GRASP_START"));

        setGripperPosition(closeAngle);
        waitForServo();

        result.commandDurationMS =
            getCommandCompletionTime()
            - getLastCommandTime();

        Serial.println(F("ACTUATION_COMPLETE"));

        // Physical lifting and transportation
        readInput(
            result.notes,
            sizeof(result.notes),
            F("Lift, transport and lower the object. "
              "Press ENTER when finished.")
        );

        // Release object
        releaseObject(openAngle);

        Serial.println(F("GRASP_END"));

        // Record observations
        result.graspSuccess = readBool(
            F("Was the complete grasp cycle successful? (y/n)")
        );

        result.slipObserved = readBool(
            F("Was slipping observed? (y/n)")
        );

        result.deformationObserved = readBool(
            F("Was object deformation observed? (y/n)")
        );

        result.damageObserved = readBool(
            F("Was permanent damage observed? (y/n)")
        );

        result.responseTimeS = readFloat(
            F("Measured response time (s), "
              "or ENTER if unavailable:")
        );

        result.cycleDurationS = readFloat(
            F("Measured cycle duration (s), "
              "or ENTER if unavailable:")
        );

        readInput(
            result.failureMode,
            sizeof(result.failureMode),
            F("Describe failure mode, if applicable:")
        );

        readInput(
            result.notes,
            sizeof(result.notes),
            F("Additional observations:")
        );

        // Output experimental data
        Serial.println(F("CSV_GRASP"));
        printGraspTestResult(result);

        // Continue or terminate experiment
        if (trial < trials) {

            if (!readBool(
                F("Continue to next trial? (y/n)")
            )) {
                break;
            }
        }
    }

    Serial.println(F("Grasp test complete."));
}

// ========================================
// HOLDING FORCE CSV HEADER
// ========================================

void printHoldingForceTestHeader() {

    Serial.println(
        F("object_id,"
          "object_class,"
          "trial_number,"
          "object_mass_g,"
          "gripper_mass_g,"
          "target_servo_angle_deg,"
          "vacuum_used,"
          "vacuum_activation_duration_ms,"
          "maximum_holding_force_n,"
          "slip_observed,"
          "failure_mode,"
          "notes")
    );
}

// ========================================
// HOLDING FORCE CSV RESULT
// ========================================

void printHoldingForceTestResult(
    const HoldingForceTestResult &result
) {

    printCSVString(result.objectID);
    Serial.print(',');

    printCSVString(result.objectClass);
    Serial.print(',');

    Serial.print(result.trialNumber);
    Serial.print(',');

    printCSVFloat(result.objectMassG);
    Serial.print(',');

    printCSVFloat(result.gripperMassG);
    Serial.print(',');

    Serial.print(result.targetServoAngle);
    Serial.print(',');

    printCSVBool(result.vacuumUsed);
    Serial.print(',');

    Serial.print(result.vacuumActivationTimeMS);
    Serial.print(',');

    printCSVFloat(result.maximumHoldingForceN);
    Serial.print(',');

    printCSVBool(result.slipObserved);
    Serial.print(',');

    printCSVString(result.failureMode);
    Serial.print(',');

    printCSVString(result.notes);
    Serial.println();
}

// ========================================
// EXPERIMENT 2: HOLDING FORCE
// ========================================

void runHoldingForceTest() {

    Serial.println();
    Serial.println(F("=============================="));
    Serial.println(F("HOLDING FORCE TEST"));
    Serial.println(F("=============================="));

    HoldingForceTestResult result{};

    // Object and gripper information
    readInput(
        result.objectID,
        sizeof(result.objectID),
        F("Enter object ID:")
    );

    readInput(
        result.objectClass,
        sizeof(result.objectClass),
        F("Enter object class:")
    );

    result.objectMassG = readFloat(
        F("Enter object mass (g):")
    );

    result.gripperMassG = readFloat(
        F("Enter total assembled gripper mass (g):")
    );

    // Experimental settings
    int trials = readInt(
        F("Enter number of trials (minimum 5):"),
        MIN_TRIALS,
        100
    );

    int openAngle = readInt(
        F("Enter calibrated open servo angle:"),
        SERVO_MIN,
        SERVO_MAX
    );

    int closeAngle = readInt(
        F("Enter calibrated grasp servo angle:"),
        SERVO_MIN,
        SERVO_MAX
    );

    result.targetServoAngle = closeAngle;
    result.vacuumUsed = false;
    result.vacuumActivationTimeMS = 0;

    Serial.println(F("CSV_HEADER_HOLDING_FORCE"));
    printHoldingForceTestHeader();

    // ====================================
    // REPEATED TRIALS
    // ====================================

    for (int trial = 1; trial <= trials; trial++) {

        result.trialNumber = trial;

        Serial.println();
        Serial.print(F("Trial "));
        Serial.print(trial);
        Serial.print(F(" of "));
        Serial.println(trials);

        moveToPosition(openAngle);

        readInput(
            result.notes,
            sizeof(result.notes),
            F("Position object and prepare dynamometer. "
              "Press ENTER when ready.")
        );

        // Establish grasp
        moveToPosition(closeAngle);

        // Physical force measurement
        readInput(
            result.notes,
            sizeof(result.notes),
            F("Apply pulling force at a consistent rate. "
              "Stop at grasp failure or the safe test limit. "
              "Press ENTER when finished.")
        );

        // Release object
        releaseObject(openAngle);

        // Record actual measurement
        result.maximumHoldingForceN = readFloat(
            F("Enter measured peak force (N), "
              "or ENTER if unavailable:")
        );

        result.slipObserved = readBool(
            F("Was slipping observed? (y/n)")
        );

        readInput(
            result.failureMode,
            sizeof(result.failureMode),
            F("Describe failure mode or state "
              "if the safe test limit was reached:")
        );

        readInput(
            result.notes,
            sizeof(result.notes),
            F("Additional observations:")
        );

        // Output experimental data
        Serial.println(F("CSV_HOLDING_FORCE"));
        printHoldingForceTestResult(result);

        if (trial < trials) {

            if (!readBool(
                F("Continue to next trial? (y/n)")
            )) {
                break;
            }
        }
    }

    Serial.println(F("Holding force test complete."));
}
