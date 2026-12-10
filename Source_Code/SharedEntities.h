#pragma once
// ============================================================
// SharedEntities.h  -  NeuroMed
// Shared structs & enums used by ALL team members.
// Owner: Student 3
// ============================================================
#include <string>

// How urgent the patient is (derived from ESI level)
enum PriorityLevel {
    CRITICAL,   // ESI 1
    HIGH,       // ESI 2
    MEDIUM,     // ESI 3
    LOW         // ESI 4-5
};

// Ambulance state (used by AmbulanceHeap)
enum AmbulanceStatus {
    AVAILABLE,
    BUSY
};

// Patient state inside the hospital (used by HospitalSearch / InternalQueues)
enum Status {
    WAITING,
    IN_ER,
    IN_OR,
    OUTPATIENT,
    DISCHARGED
};

struct PatientRecord {
    int         id            = 0;
    std::string name          = "";
    int         age           = 0;

    // Incident location (for ambulance distance)
    double      x             = 0.0;
    double      y             = 0.0;

    // Vital signs (input to the AI checker)
    int         heartRate     = 75;     // bpm   (0 = no pulse)
    int         systolicBP    = 120;    // mmHg
    int         spo2          = 98;     // %
    int         painLevel     = 0;      // 0..10
    bool        conscious     = true;
    bool        breathing     = true;

    // Filled by AISymptomChecker::evaluate()
    double      priorityScore = 0.0;    // 0..100 (higher = more urgent)
    int         esiLevel      = 5;      // 1 (critical) .. 5 (non-urgent)

    Status      status        = WAITING;
    std::string nationalID;
    long long timestamp = 0;
    unsigned long long queueOrder = 0;
    int assignedAmbulanceID = -1;
    int roadNode = 0;
    bool needsSurgery = false;
    double criticalTimeRemaining = 1440.0;
};

struct AIReport {
    double        priorityScore = 0.0;
    int           esiLevel      = 5;
    PriorityLevel level         = LOW;
    std::string   instructions  = "";
};

struct Ambulance {
    int ambulanceID = -1;
    std::string driverName;
    bool isAvailable = false;
    double currentX = 0.0, currentY = 0.0;
    bool isAdvancedLifeSupport = false;
    int roadNode = 0;
};
