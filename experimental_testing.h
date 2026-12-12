
#ifndef EXPERIMENTAL_TESTING_H
#define EXPERIMENTAL_TESTING_H

#include <Arduino.h>

// ========================================
// EXPERIMENTAL CONFIGURATION
// ========================================

constexpr int MIN_TRIALS = 5;

// ========================================
// EXPERIMENTAL DATA STRUCTURES
// ========================================

struct GraspTestResult {

    char objectID[25];
    char objectClass[25];

    int trialNumber;

    float objectMassG;
    float liftingHeightMM;
    float transportDistanceMM;

    int initialServoAngle;
    int targetServoAngle;

    bool vacuumUsed;

    unsigned long vacuumActivationTimeMS;
    unsigned long commandDurationMS;

    float responseTimeS;
    float cycleDurationS;

    bool graspSuccess;
    bool slipObserved;
    bool deformationObserved;
    bool damageObserved;

    char failureMode[49];
    char notes[65];
};

struct HoldingForceTestResult {

    char objectID[25];
    char objectClass[25];

    int trialNumber;

    float objectMassG;
    float gripperMassG;

    int targetServoAngle;

    bool vacuumUsed;

    unsigned long vacuumActivationTimeMS;

    float maximumHoldingForceN;

    bool slipObserved;

    char failureMode[49];
    char notes[65];
};

// ========================================
// EXPERIMENTAL PROCEDURES
// ========================================

void runGraspTest();
void runHoldingForceTest();

// ========================================
// DATA OUTPUT
// ========================================

void printGraspTestHeader();
void printHoldingForceTestHeader();

void printGraspTestResult(
    const GraspTestResult &result
);

void printHoldingForceTestResult(
    const HoldingForceTestResult &result
);

#endif
