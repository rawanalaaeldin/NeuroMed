#pragma once

#include "SharedEntities.h"
#include "RoadGraph.h"

class AmbulanceMaxHeap
{
public:
    AmbulanceMaxHeap();
    explicit AmbulanceMaxHeap(int initialCapacity);
    ~AmbulanceMaxHeap();

    AmbulanceMaxHeap(const AmbulanceMaxHeap&) = delete;
    AmbulanceMaxHeap& operator=(const AmbulanceMaxHeap&) = delete;

    // Time Complexity: O(log N) for the heap insertion path; the resize is amortized O(1).
    void insert(PatientRecord p);

    // Time Complexity: O(log N) because the root is removed and sifted down.
    PatientRecord popCritical();

    // Time Complexity: O(1)
    bool isEmpty() const;

    // Time Complexity: O(1)
    int getSize() const;

    // Time Complexity: O(1) using the Euclidean distance formula.
    double calculateDistance(double x1, double y1, double x2, double y2) const;

    // Time Complexity: O(A), where A is the ambulance count, since it scans the raw array.
    int dispatchAmbulance(Ambulance arr[], int ambCount, PatientRecord& patient);

    int dispatchAmbulance(Ambulance arr[], int count, PatientRecord& patient, const RoadGraph& roads);

private:
    // Time Complexity: O(log N)
    void heapifyUp(int index);

    // Time Complexity: O(log N)
    void heapifyDown(int index);

    // Time Complexity: Amortized O(1) because the array doubles when full.
    void resizeIfNeeded();

    // Time Complexity: O(1)
    void swap(PatientRecord& a, PatientRecord& b);

    // Time Complexity: O(1)
    bool hasHigherPriority(const PatientRecord& left, const PatientRecord& right) const;

    PatientRecord* heapData_;
    int capacity_;
    int size_;
    unsigned long long nextOrder_ = 0;
};
