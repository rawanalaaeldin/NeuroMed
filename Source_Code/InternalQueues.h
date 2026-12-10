#pragma once
#include "SharedEntities.h"
#include <cstddef>
// Manual dynamic array binary heap; no STL containers.
class PatientHeap {
public:
    explicit PatientHeap(bool surgical = false);
    ~PatientHeap();
    PatientHeap(const PatientHeap&) = delete;
    PatientHeap& operator=(const PatientHeap&) = delete;
    void insert(const PatientRecord& p);
    PatientRecord pop();
    bool isEmpty() const;
    std::size_t size() const;
    PatientRecord getPatientById(int id) const;
    bool removePatient(int id);
    bool updatePatient(const PatientRecord& p);
private:
    PatientRecord* data_;
    int count_, capacity_;
    bool surgical_;
    unsigned long long nextOrder_;
    bool higher(const PatientRecord& a, const PatientRecord& b) const;
    void up(int i);
    void down(int i);
};
class ERMaxHeap : public PatientHeap {
public:
    ERMaxHeap();
    void insertERPatient(const PatientRecord& p);
    PatientRecord popNextERPatient();
};
class ORMaxHeap : public PatientHeap {
public:
    ORMaxHeap();
    void insertORPatient(const PatientRecord& p);
    PatientRecord popNextORPatient();
};
class CircularOutpatientQueue {
public:
    explicit CircularOutpatientQueue(int capacity = 100);
    ~CircularOutpatientQueue();
    CircularOutpatientQueue(const CircularOutpatientQueue&) = delete;
    CircularOutpatientQueue& operator=(const CircularOutpatientQueue&) = delete;
    bool enqueue(const PatientRecord& p);
    PatientRecord dequeue();
    bool isEmpty() const;
    bool isFull() const;
    int getCount() const;
    PatientRecord escalatePatientStatus(int id, ERMaxHeap& er);
private:
    PatientRecord* data_;
    int capacity_, front_, count_;
};
