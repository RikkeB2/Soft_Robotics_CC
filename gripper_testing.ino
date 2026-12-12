
#include <Arduino.h>
#include <string.h>
#include "gripper_control.h"
#include "experimental_testing.h"

// ========================================
// SERIAL INPUT
// ========================================

static void readCommand(char *input, size_t capacity) {

    while (true) {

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

// ========================================
// MAIN MENU
// ========================================

void printMainMenu() {

    Serial.println();
    Serial.println(F("================================"));
    Serial.println(F("  SOFT GRIPPER TESTING SYSTEM"));
    Serial.println(F("================================"));
    Serial.println(F("1 = Manual control / calibration"));
    Serial.println(F("2 = Grasp and repeatability test"));
    Serial.println(F("3 = Holding force test"));
    Serial.println(F("4 = System status"));
    Serial.println(F("5 = Stop servo movement"));
    Serial.println(F("================================"));
    Serial.println(F("Select an option:"));
}

// ========================================
// SYSTEM STATUS
// ========================================

void printSystemStatus() {

    Serial.println();
    Serial.println(F("--- SYSTEM STATUS ---"));

    Serial.print(F("Commanded servo angle: "));
    Serial.print(getCommandedPosition());
    Serial.println(F(" deg"));

    Serial.print(F("Target servo angle: "));
    Serial.print(getTargetPosition());
    Serial.println(F(" deg"));

    Serial.print(F("Command sequence: "));

    if (isCommandSequenceComplete()) {
        Serial.println(F("Complete"));
    }
    else {
        Serial.println(F("In progress"));
    }

    Serial.print(F("Last command timestamp: "));
    Serial.print(getLastCommandTime());
    Serial.println(F(" ms"));

    if (isCommandSequenceComplete()) {

        Serial.print(F("Last command duration: "));

        Serial.print(
            getCommandCompletionTime()
            - getLastCommandTime()
        );

        Serial.println(F(" ms"));
    }

    Serial.println(F("---------------------"));
}

// ========================================
// MANUAL CONTROL MENU
// ========================================

void printManualMenu() {

    Serial.println();
    Serial.println(F("================================"));
    Serial.println(F("       MANUAL CONTROL"));
    Serial.println(F("================================"));

    Serial.println(F("3 = Servo +5 degrees"));
    Serial.println(F("4 = Servo -5 degrees"));
    Serial.println(F("5 = Stop servo increments"));

    Serial.println(F("+ = Servo +1 degree"));
    Serial.println(F("- = Servo -1 degree"));

    Serial.println(F("a = Set specific servo angle"));
    Serial.println(F("s = System status"));
    Serial.println(F("m = Show manual menu"));
    Serial.println(F("q = Return to main menu"));

    Serial.println(F("================================"));
}

// ========================================
// MANUAL SERVO POSITION
// ========================================

void enterServoAngle() {

    Serial.println(
        F("Enter a mechanically safe servo angle:")
    );

    char input[16];
    readCommand(input, sizeof(input));

    char *end;

    long angle = strtol(
        input,
        &end,
        10
    );

    if (input[0] == '\0' ||
        *end != '\0' ||
        angle < SERVO_MIN ||
        angle > SERVO_MAX) {

        Serial.println(F("Invalid servo angle."));
        return;
    }

    setGripperPosition((int)angle);

    Serial.print(F("Target angle: "));
    Serial.println(getTargetPosition());
}

// ========================================
// MANUAL CONTROL MODE
// ========================================

void runManualControl() {

    printManualMenu();

    while (true) {

        char command[16];
        readCommand(command, sizeof(command));

        if (strcmp(command, "3") == 0) {

            setGripperPosition(
                getCommandedPosition() + 5
            );

            Serial.print(F("Target angle: "));
            Serial.println(getTargetPosition());
        }

        else if (strcmp(command, "4") == 0) {

            setGripperPosition(
                getCommandedPosition() - 5
            );

            Serial.print(F("Target angle: "));
            Serial.println(getTargetPosition());
        }

        else if (strcmp(command, "+") == 0) {

            setGripperPosition(
                getCommandedPosition() + 1
            );

            Serial.print(F("Target angle: "));
            Serial.println(getTargetPosition());
        }

        else if (strcmp(command, "-") == 0) {

            setGripperPosition(
                getCommandedPosition() - 1
            );

            Serial.print(F("Target angle: "));
            Serial.println(getTargetPosition());
        }

        else if (strcmp(command, "5") == 0) {

            stopServo();

            Serial.println(
                F("Servo increments stopped")
            );
        }

        else if (strcmp(command, "a") == 0) {

            enterServoAngle();
        }

        else if (strcmp(command, "s") == 0) {

            printSystemStatus();
        }

        else if (strcmp(command, "m") == 0) {

            printManualMenu();
        }

        else if (strcmp(command, "q") == 0) {

            stopServo();

            Serial.println(
                F("Returning to main menu")
            );

            return;
        }

        else if (command[0] != '\0') {

            Serial.println(F("Unknown command."));
        }
    }
}

// ========================================
// ARDUINO SETUP
// ========================================

void setup() {

    Serial.begin(9600);

    initialiseGripper();

    Serial.println();
    Serial.println(F("System initialised."));
    Serial.println(F("FS90 servo connected."));

    printMainMenu();
}

// ========================================
// ARDUINO MAIN LOOP
// ========================================

void loop() {

    char command[16];
    readCommand(command, sizeof(command));

    if (strcmp(command, "1") == 0) {

        runManualControl();
    }

    else if (strcmp(command, "2") == 0) {

        runGraspTest();
    }

    else if (strcmp(command, "3") == 0) {

        runHoldingForceTest();
    }

    else if (strcmp(command, "4") == 0) {

        printSystemStatus();
    }

    else if (strcmp(command, "5") == 0) {

        stopServo();

        Serial.println(
            F("Servo movement stopped.")
        );
    }

    else if (command[0] != '\0') {

        Serial.println(F("Invalid menu option."));
    }

    printMainMenu();
}
