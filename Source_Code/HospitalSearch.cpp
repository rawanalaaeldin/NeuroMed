// HospitalSearch.cpp
#include "HospitalSearch.h"

HospitalSearch::HospitalSearch() : count_(0) {
    for (int i = 0; i < TABLE_SIZE; ++i) table_[i] = nullptr;
    for (int i = 0; i < TABLE_SIZE; ++i) national_[i] = nullptr;
}

HospitalSearch::~HospitalSearch() {
    for (int i = 0; i < TABLE_SIZE; ++i) {
        Node* cur = table_[i];
        while (cur) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        table_[i] = nullptr;
    }
}

// Index = patientID mod 101 (مع حماية من الأرقام السالبة)
int HospitalSearch::hashFunction(int patientID) const {
    int idx = patientID % TABLE_SIZE;
    if (idx < 0) idx += TABLE_SIZE;
    return idx;
}

bool HospitalSearch::insertPatient(const PatientRecord& patient) {
    if (searchByID(patient.id) != nullptr) return false;  // ممنوع التكرار

    if (!patient.nationalID.empty() && searchByNationalID(patient.nationalID)) return false;
    int idx = hashFunction(patient.id);
    Node* node = new Node(patient);
    node->next = table_[idx];   // إدراج في أول القائمة = O(1)
    table_[idx] = node;
    if (!patient.nationalID.empty()) {
        int h=nationalHash(patient.nationalID); node->nationalNext=national_[h]; national_[h]=node;
    }
    ++count_;
    return true;
}

PatientRecord* HospitalSearch::searchByID(int patientID) {
    Node* cur = table_[hashFunction(patientID)];
    while (cur) {
        if (cur->data.id == patientID) return &cur->data;
        cur = cur->next;
    }
    return nullptr;
}

bool HospitalSearch::updatePatientStatus(int patientID, Status newStatus) {
    PatientRecord* p = searchByID(patientID);
    if (!p) return false;
    p->status = newStatus;
    return true;
}

bool HospitalSearch::removePatient(int patientID) {
    int idx = hashFunction(patientID);
    Node* cur = table_[idx];
    Node* prev = nullptr;

    while (cur) {
        if (cur->data.id == patientID) {
            if (prev) prev->next = cur->next;   // العقدة في النص أو الآخر
            else      table_[idx] = cur->next;  // العقدة في أول القائمة
            if (!cur->data.nationalID.empty()) {
                int h=nationalHash(cur->data.nationalID);
                Node** link=&national_[h];
                while(*link && *link!=cur) link=&(*link)->nationalNext;
                if(*link) *link=cur->nationalNext;
            }
            delete cur;
            --count_;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;  // المريض مش موجود
}

int HospitalSearch::longestChain() const {
    int best = 0;
    for (int i = 0; i < TABLE_SIZE; ++i) {
        int len = 0;
        for (Node* c = table_[i]; c; c = c->next) ++len;
        if (len > best) best = len;
    }
    return best;
}

int HospitalSearch::nationalHash(const std::string& key) const {
    unsigned int h=0; for(unsigned char c:key) h=(h*31+c)%TABLE_SIZE; return static_cast<int>(h);
}
PatientRecord* HospitalSearch::searchByNationalID(const std::string& key) {
    if(key.empty()) return nullptr;
    for(auto node=national_[nationalHash(key)];node;node=node->nationalNext)
        if(node->data.nationalID==key) return &node->data;
    return nullptr;
}
