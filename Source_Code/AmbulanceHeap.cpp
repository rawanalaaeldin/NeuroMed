#include "AmbulanceHeap.h"

#include <cmath>
#include <iostream>
#include <limits>

AmbulanceMaxHeap::AmbulanceMaxHeap()
    : heapData_(nullptr),
      capacity_(0),
      size_(0)
{
}

AmbulanceMaxHeap::AmbulanceMaxHeap(int initialCapacity)
    : heapData_(nullptr),
      capacity_(0),
      size_(0)
{
    if (initialCapacity <= 0)
    {
        initialCapacity = 8;
    }

    heapData_ = new PatientRecord[initialCapacity];
    capacity_ = initialCapacity;
}

AmbulanceMaxHeap::~AmbulanceMaxHeap()
{
    delete[] heapData_;
    heapData_ = nullptr;
    capacity_ = 0;
    size_ = 0;
}

void AmbulanceMaxHeap::swap(PatientRecord& a, PatientRecord& b)
{
    PatientRecord temp = a;
    a = b;
    b = temp;
}

bool AmbulanceMaxHeap::hasHigherPriority(const PatientRecord& left, const PatientRecord& right) const
{
    if (left.priorityScore != right.priorityScore)
    {
        return left.priorityScore > right.priorityScore;
    }

    if (left.timestamp != right.timestamp) return left.timestamp < right.timestamp;
    return left.queueOrder < right.queueOrder;
}

void AmbulanceMaxHeap::heapifyUp(int index)
{
    while (index > 0)
    {
        int parentIndex = (index - 1) / 2;

        if (!hasHigherPriority(heapData_[index], heapData_[parentIndex]))
        {
            break;
        }

        swap(heapData_[index], heapData_[parentIndex]);
        index = parentIndex;
    }
}

void AmbulanceMaxHeap::heapifyDown(int index)
{
    while (true)
    {
        int leftChild = (2 * index) + 1;
        int rightChild = (2 * index) + 2;
        int largestIndex = index;

        if (leftChild < size_ && hasHigherPriority(heapData_[leftChild], heapData_[largestIndex]))
        {
            largestIndex = leftChild;
        }

        if (rightChild < size_ && hasHigherPriority(heapData_[rightChild], heapData_[largestIndex]))
        {
            largestIndex = rightChild;
        }

        if (largestIndex == index)
        {
            break;
        }

        swap(heapData_[index], heapData_[largestIndex]);
        index = largestIndex;
    }
}

void AmbulanceMaxHeap::resizeIfNeeded()
{
    if (size_ < capacity_)
    {
        return;
    }

    int newCapacity = (capacity_ == 0) ? 8 : capacity_ * 2;
    PatientRecord* newArray = new PatientRecord[newCapacity];

    for (int i = 0; i < size_; ++i)
    {
        newArray[i] = heapData_[i];
    }

    delete[] heapData_;
    heapData_ = newArray;
    capacity_ = newCapacity;
}

void AmbulanceMaxHeap::insert(PatientRecord p)
{
    if (heapData_ == nullptr)
    {
        capacity_ = 8;
        heapData_ = new PatientRecord[capacity_];
    }

    resizeIfNeeded();
    p.queueOrder = nextOrder_++;
    heapData_[size_] = p;
    ++size_;
    heapifyUp(size_ - 1);
}

PatientRecord AmbulanceMaxHeap::popCritical()
{
    PatientRecord emptyRecord;
    emptyRecord.id = -1;
    emptyRecord.assignedAmbulanceID = -1;
    emptyRecord.priorityScore = -1;
    emptyRecord.timestamp = -1;


    if (isEmpty())
    {
        std::cerr << "Warning: Attempted to pop from an empty AmbulanceMaxHeap." << std::endl;
        return emptyRecord;
    }

    PatientRecord root = heapData_[0];
    --size_;

    if (size_ > 0)
    {
        heapData_[0] = heapData_[size_];
        heapData_[size_] = emptyRecord;
        heapifyDown(0);
    }

    return root;
}

bool AmbulanceMaxHeap::isEmpty() const
{
    return size_ == 0;
}

int AmbulanceMaxHeap::getSize() const
{
    return size_;
}

double AmbulanceMaxHeap::calculateDistance(double x1, double y1, double x2, double y2) const
{
    const double dx = x2 - x1;
    const double dy = y2 - y1;
    return std::sqrt((dx * dx) + (dy * dy));
}

int AmbulanceMaxHeap::dispatchAmbulance(Ambulance arr[], int ambCount, PatientRecord& patient)
{
    if (arr == nullptr || ambCount <= 0)
    {
        return -1;
    }

    int bestIndex = -1;
    double shortestDistance = std::numeric_limits<double>::max();
    // ESI 1 prefers reachable ALS; BLS is the fallback.
    for (int pass = 0; pass < 2 && bestIndex == -1; ++pass) {
        for (int i = 0; i < ambCount; ++i) {
            if (!arr[i].isAvailable) continue;
            if (patient.esiLevel == 1 && pass == 0 && !arr[i].isAdvancedLifeSupport) continue;
            double distance = calculateDistance(patient.x, patient.y, arr[i].currentX, arr[i].currentY);
            if (distance < shortestDistance) { shortestDistance = distance; bestIndex = i; }
        }
        if (patient.esiLevel != 1) break;
    }

    if (bestIndex == -1)
    {
        return -1;
    }

    patient.assignedAmbulanceID = arr[bestIndex].ambulanceID;
    arr[bestIndex].isAvailable = false;
    return patient.assignedAmbulanceID;
}

int AmbulanceMaxHeap::dispatchAmbulance(Ambulance arr[], int count, PatientRecord& patient, const RoadGraph& roads) {
    if(!arr || count<=0) return -1;
    int best=-1; double shortest=std::numeric_limits<double>::infinity();
    for(int pass=0;pass<2 && best<0;++pass) {
        for(int i=0;i<count;++i) {
            if(!arr[i].isAvailable) continue;
            if(patient.esiLevel==1 && pass==0 && !arr[i].isAdvancedLifeSupport) continue;
            double d=roads.shortestDistance(patient.roadNode,arr[i].roadNode);
            if(d<shortest) { shortest=d; best=i; }
        }
        if(patient.esiLevel!=1) break;
    }
    if(best<0) return -1;
    arr[best].isAvailable=false; patient.assignedAmbulanceID=arr[best].ambulanceID;
    return patient.assignedAmbulanceID;
}
