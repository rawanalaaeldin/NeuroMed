#include "InternalQueues.h"
#include "AI_Checker.h"
#include <stdexcept>
#include <utility>
PatientHeap::PatientHeap(bool surgical) : data_(new PatientRecord[8]), count_(0), capacity_(8), surgical_(surgical), nextOrder_(0) {}
PatientHeap::~PatientHeap() { delete[] data_; }
bool PatientHeap::higher(const PatientRecord& a, const PatientRecord& b) const {
    if (surgical_ && a.criticalTimeRemaining != b.criticalTimeRemaining)
        return a.criticalTimeRemaining < b.criticalTimeRemaining;
    if (a.priorityScore != b.priorityScore) return a.priorityScore > b.priorityScore;
    if (a.timestamp != b.timestamp) return a.timestamp < b.timestamp;
    return a.queueOrder < b.queueOrder;
}
void PatientHeap::up(int i) {
    while (i > 0) { int parent = (i-1)/2; if (!higher(data_[i], data_[parent])) break;
        std::swap(data_[i],data_[parent]); i=parent; }
}
void PatientHeap::down(int i) {
    while (2*i+1<count_) {
        int best=2*i+1;
        if (best+1<count_ && higher(data_[best+1],data_[best])) ++best;
        if (!higher(data_[best],data_[i])) break;
        std::swap(data_[best],data_[i]); i=best;
    }
}
void PatientHeap::insert(const PatientRecord& p) {
    if (count_==capacity_) {
        auto replacement = new PatientRecord[capacity_*2];
        try { for(int i=0;i<count_;++i) replacement[i]=data_[i]; }
        catch (...) { delete[] replacement; throw; }
        delete[] data_; data_=replacement; capacity_*=2;
    }
    data_[count_]=p; data_[count_].queueOrder=nextOrder_++; up(count_++);
}
PatientRecord PatientHeap::pop() {
    if (isEmpty()) throw std::out_of_range("Heap is empty");
    PatientRecord result=data_[0]; --count_;
    if(count_) { data_[0]=data_[count_]; down(0); }
    return result;
}
bool PatientHeap::isEmpty() const { return count_==0; }
std::size_t PatientHeap::size() const { return static_cast<std::size_t>(count_); }
PatientRecord PatientHeap::getPatientById(int id) const {
    for(int i=0;i<count_;++i) if(data_[i].id==id) return data_[i];
    throw std::out_of_range("Patient not found");
}
bool PatientHeap::removePatient(int id) {
    for(int i=0;i<count_;++i) if(data_[i].id==id) {
        --count_; if(i<count_) { data_[i]=data_[count_]; down(i); up(i); } return true;
    }
    return false;
}
bool PatientHeap::updatePatient(const PatientRecord& p) {
    for(int i=0;i<count_;++i) if(data_[i].id==p.id) {
        auto order=data_[i].queueOrder; data_[i]=p; data_[i].queueOrder=order;
        down(i); up(i); return true;
    }
    return false;
}
ERMaxHeap::ERMaxHeap() : PatientHeap(false) {}
void ERMaxHeap::insertERPatient(const PatientRecord& p) { auto copy=p; copy.status=IN_ER; insert(copy); }
PatientRecord ERMaxHeap::popNextERPatient() { return pop(); }
ORMaxHeap::ORMaxHeap() : PatientHeap(true) {}
void ORMaxHeap::insertORPatient(const PatientRecord& p) { auto copy=p; copy.status=IN_OR; insert(copy); }
PatientRecord ORMaxHeap::popNextORPatient() { return pop(); }
CircularOutpatientQueue::CircularOutpatientQueue(int c) : data_(nullptr), capacity_(c), front_(0), count_(0) {
    if(c<=0) throw std::invalid_argument("Capacity must be positive");
    data_=new PatientRecord[c];
}
CircularOutpatientQueue::~CircularOutpatientQueue() { delete[] data_; }
bool CircularOutpatientQueue::isEmpty() const { return count_==0; }
bool CircularOutpatientQueue::isFull() const { return count_==capacity_; }
int CircularOutpatientQueue::getCount() const { return count_; }
bool CircularOutpatientQueue::enqueue(const PatientRecord& p) {
    if(isFull()) return false;
    auto copy=p; copy.status=OUTPATIENT; data_[(front_+count_)%capacity_]=copy; ++count_; return true;
}
PatientRecord CircularOutpatientQueue::dequeue() {
    if(isEmpty()) throw std::out_of_range("Outpatient queue is empty");
    auto p=data_[front_]; front_=(front_+1)%capacity_; --count_; return p;
}
PatientRecord CircularOutpatientQueue::escalatePatientStatus(int id, ERMaxHeap& er) {
    int pos=-1;
    for(int i=0;i<count_;++i) if(data_[(front_+i)%capacity_].id==id) { pos=i; break; }
    if(pos<0) throw std::out_of_range("Patient not found in outpatient queue");
    auto p=data_[(front_+pos)%capacity_];
    // Simulate deterioration, then recompute through the same rules engine.
    p.conscious=false; AISymptomChecker().evaluate(p); p.status=IN_ER;
    er.insertERPatient(p);
    for(int i=pos;i<count_-1;++i) data_[(front_+i)%capacity_]=data_[(front_+i+1)%capacity_];
    --count_; return p;
}
