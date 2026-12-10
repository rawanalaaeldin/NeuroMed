// HospitalSearch.h
// الطالب الثاني: جدول التجزئة (Hash Table) لسجلات المرضى
// - حجم ثابت 101
// - Separate Chaining باستخدام Singly Linked List
#pragma once
#include "SharedEntities.h"

class HospitalSearch {
public:
    static const int TABLE_SIZE = 101;

    HospitalSearch();
    ~HospitalSearch();

    // منع النسخ (الجدول بيمتلك مؤشرات)
    HospitalSearch(const HospitalSearch&) = delete;
    HospitalSearch& operator=(const HospitalSearch&) = delete;

    // O(1) في المتوسط. بترجع false لو الـ ID موجود قبل كده.
    bool insertPatient(const PatientRecord& patient);

    // O(1) في المتوسط. بترجع مؤشر للسجل أو nullptr لو مش موجود.
    PatientRecord* searchByID(int patientID);

    // O(1) في المتوسط. بترجع false لو المريض مش موجود.
    bool updatePatientStatus(int patientID, Status newStatus);

    // حذف مريض (مثلا بعد الخروج). O(1) في المتوسط.
    // بترجع false لو المريض مش موجود.
    bool removePatient(int patientID);

    PatientRecord* searchByNationalID(const std::string& nationalID);

    int size() const { return count_; }

    // لأغراض الاختبار: طول أطول سلسلة (قياس التصادم)
    int longestChain() const;

private:
    struct Node {
        PatientRecord data;
        Node* next;
        Node* nationalNext;
        explicit Node(const PatientRecord& p) : data(p), next(nullptr), nationalNext(nullptr) {}
    };

    Node* table_[TABLE_SIZE];
    Node* national_[TABLE_SIZE];
    int nationalHash(const std::string& key) const;
    int count_;

    int hashFunction(int patientID) const;
};
