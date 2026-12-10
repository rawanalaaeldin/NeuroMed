// ============================================================
// ML_Model.cpp  -  NeuroMed
// Inference for the logistic-regression risk model.
// Feature order and formulas MUST match train_model.py.
// Owner: Student 3
// ============================================================
#include "ML_Model.h"
#include "ML_Weights.h"
#include <algorithm>
#include <cmath>

double MLRiskModel::predictRisk(const PatientRecord& p) const {
    double f[ML_NUM_FEATURES];

    f[0] = std::abs(static_cast<double>(p.heartRate) - 80) / 40.0;                        // hr_dev
    f[1] = std::abs(static_cast<double>(p.systolicBP) - 120) / 50.0;                      // bp_dev
    f[2] = std::max(0.0, 95.0 - p.spo2) / 10.0;                          // spo2_deficit
    f[3] = std::max(0, std::min(10, p.painLevel)) / 10.0;            // pain
    // age_risk: elderly (>=65) or infant (1-2). age 0 = unknown -> no risk.
    f[4] = (p.age >= 65 || (p.age >= 1 && p.age <= 2)) ? 1.0 : 0.0;
    f[5] = p.conscious ? 0.0 : 1.0;                                  // unconscious
    f[6] = p.breathing ? 0.0 : 1.0;                                  // not_breathing

    double z = ML_BIAS;
    for (int i = 0; i < ML_NUM_FEATURES; ++i) z += ML_WEIGHTS[i] * f[i];

    z = std::max(-30.0, std::min(30.0, z));       // avoid overflow in exp
    return 1.0 / (1.0 + std::exp(-z));            // sigmoid
}

double MLRiskModel::riskScore(const PatientRecord& p) const {
    return predictRisk(p) * 100.0;
}

bool MLRiskModel::isHighRisk(const PatientRecord& p, double threshold) const {
    return predictRisk(p) >= threshold;
}
