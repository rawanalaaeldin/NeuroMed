#include "AI_Checker.h"
#include <algorithm>

double AISymptomChecker::calculatePriorityScore(const PatientRecord& p) const {
    double s = 0;
    s += (p.heartRate <= 0 || p.heartRate < 40 || p.heartRate > 140) ? 25 :
         (p.heartRate < 50 || p.heartRate > 120) ? 18 :
         (p.heartRate < 60 || p.heartRate > 100) ? 8 : 0;
    s += (p.systolicBP < 70 || p.systolicBP > 200) ? 25 :
         (p.systolicBP < 90 || p.systolicBP > 180) ? 20 :
         (p.systolicBP < 100 || p.systolicBP > 140) ? 8 : 0;
    s += p.spo2 < 85 ? 30 : p.spo2 < 90 ? 25 : p.spo2 < 95 ? 12 : 0;
    s += 2 * std::max(0, std::min(10, p.painLevel));
    return std::min(100.0, s);
}
int AISymptomChecker::calculateESI(double s, const PatientRecord& p) const {
    if (p.heartRate <= 0 || !p.breathing || !p.conscious || p.spo2 < 85) return 1;
    return s >= 80 ? 1 : s >= 60 ? 2 : s >= 40 ? 3 : s >= 20 ? 4 : 5;
}
PriorityLevel AISymptomChecker::levelFromESI(int esi) const {
    return esi == 1 ? CRITICAL : esi == 2 ? HIGH : esi == 3 ? MEDIUM : LOW;
}
std::string AISymptomChecker::buildInstructions(int esi, const PatientRecord& p) const {
    const std::string prefix = "Educational simulation only. Follow emergency dispatcher instructions. ";
    if (p.heartRate <= 0 || !p.breathing) return prefix + "CPR scenario: request emergency assistance and an AED; follow dispatcher-led CPR.";
    if (!p.conscious) return prefix + "Recovery position scenario: monitor breathing and follow the dispatcher.";
    if (esi == 1) return prefix + "Critical scenario: stay with the patient and monitor breathing.";
    if (esi == 2) return prefix + "High-priority scenario: monitor the patient while waiting for assistance.";
    return prefix + "Wait for assessment and report any change in symptoms.";
}
AIReport AISymptomChecker::evaluate(PatientRecord& p) const {
    AIReport r;
    r.priorityScore = calculatePriorityScore(p);
    r.esiLevel = calculateESI(r.priorityScore, p);
    if (r.esiLevel == 1) r.priorityScore = std::max(80.0, r.priorityScore);
    r.level = levelFromESI(r.esiLevel);
    r.instructions = buildInstructions(r.esiLevel, p);
    p.priorityScore = r.priorityScore; p.esiLevel = r.esiLevel;
    return r;
}
AIReport AISymptomChecker::generateCPRInstructions(const PatientRecord& p) const {
    PatientRecord copy = p;
    return evaluate(copy);
}
