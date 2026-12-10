#pragma once
// ============================================================
// AI_Checker.h  -  NeuroMed
// Declarations only. Implementation is in AI_Checker.cpp
// Owner: Student 3
// ============================================================
#include "SharedEntities.h"

class AISymptomChecker {
public:
    // Priority score 0..100 from heart rate, blood pressure, SpO2, pain.
    double calculatePriorityScore(const PatientRecord& patient) const;

    // ESI level 1..5 from the score (with critical overrides).
    int calculateESI(double score, const PatientRecord& patient) const;

    // Full evaluation: fills patient.priorityScore / esiLevel
    // and returns a report with first-aid instructions.
    AIReport evaluate(PatientRecord& patient) const;

    // First-aid / CPR instructions for the caller until the ambulance arrives.
    AIReport generateCPRInstructions(const PatientRecord& patient) const;

private:
    PriorityLevel levelFromESI(int esi) const;
    std::string   buildInstructions(int esi, const PatientRecord& patient) const;
};
