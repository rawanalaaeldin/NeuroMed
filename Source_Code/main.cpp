#include "AI_Checker.h"
#include "ML_Model.h"
#include "HospitalSearch.h"
#include "InternalQueues.h"
#include "AmbulanceHeap.h"
#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
long long now() { return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
void demo() {
    AISymptomChecker ai; MLRiskModel ml; HospitalSearch records;
    AmbulanceMaxHeap calls; ERMaxHeap er; ORMaxHeap surgery; CircularOutpatientQueue clinic;
    RoadGraph roads(3); roads.addRoad(0,1,3); roads.addRoad(1,2,2); roads.addRoad(0,2,10);
    Ambulance fleet[2];
    for(int i=0;i<2;++i) { fleet[i].ambulanceID=i+1; fleet[i].isAvailable=true; fleet[i].roadNode=i+1; }
    fleet[1].isAdvancedLifeSupport=true;
    PatientRecord p; p.id=1; p.name="Routine"; p.nationalID="DEMO-1"; p.timestamp=now();
    ai.evaluate(p); records.insertPatient(p); clinic.enqueue(p); records.updatePatientStatus(p.id,OUTPATIENT);
    p.id=2; p.name="Critical"; p.nationalID="DEMO-2"; p.heartRate=0; p.timestamp=now();
    auto r=ai.evaluate(p); records.insertPatient(p); calls.insert(p);
    p=calls.popCritical(); int vehicle=calls.dispatchAmbulance(fleet,2,p,roads);
    er.insertERPatient(p); records.updatePatientStatus(p.id,IN_ER);
    std::cout<<"Critical patient ESI: "<<r.esiLevel<<", score: "<<r.priorityScore<<", ambulance: "<<vehicle<<"\n";
    std::cout<<r.instructions<<"\nML second opinion: "<<ml.predictRisk(p)<<"\n";
    p=clinic.escalatePatientStatus(1,er); *records.searchByID(1)=p;
    std::cout<<"Escalated patient ESI: "<<p.esiLevel<<", status IN_ER\n";
    p.id=3; p.name="Surgery"; p.nationalID="DEMO-3"; p.needsSurgery=true; p.criticalTimeRemaining=30;
    records.insertPatient(p); surgery.insertORPatient(p); records.updatePatientStatus(3,IN_OR);
    std::cout<<"Surgical patient: "<<surgery.popNextORPatient().name<<"\n";
    std::cout<<"National ID lookup: "<<records.searchByNationalID("DEMO-2")->name<<"\nDemo completed.\n";
}
void interactive() {
    AISymptomChecker ai; MLRiskModel ml; HospitalSearch records;
    AmbulanceMaxHeap calls; ERMaxHeap er; ORMaxHeap surgery; CircularOutpatientQueue clinic;
    Ambulance fleet[2];
    for(int i=0;i<2;++i) {fleet[i].ambulanceID=i+1;fleet[i].isAvailable=true;fleet[i].currentX=i*5.0;}
    fleet[0].isAdvancedLifeSupport=true;
    while(true) {
        std::cout<<"\n1 Register patient  2 Dispatch next call  3 Find patient  4 Escalate clinic patient\n5 Treat ER  6 Treat OR  7 Serve clinic  8 Release ambulance  0 Exit\n> ";
        int choice;
        if(!(std::cin>>choice)) { if(std::cin.eof()) return; std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n'); std::cout<<"Enter a menu number.\n";continue; }
        if(choice==0) return;
        try {
            int id;
            if(choice==1) {
                PatientRecord p; int conscious,breathing,surgical;
                std::cout<<"ID, name (one word), age, heart rate, systolic BP, SpO2, pain, conscious(0/1), breathing(0/1), surgery(0/1):\n";
                if(!(std::cin>>p.id>>p.name>>p.age>>p.heartRate>>p.systolicBP>>p.spo2>>p.painLevel>>conscious>>breathing>>surgical)) throw std::invalid_argument("Invalid input");
                if(p.id<=0 || p.age<0 || p.heartRate<0 || p.systolicBP<0 || p.spo2<0 || p.spo2>100 || p.painLevel<0 || p.painLevel>10 || (conscious!=0 && conscious!=1) || (breathing!=0 && breathing!=1) || (surgical!=0 && surgical!=1)) throw std::invalid_argument("Input outside allowed range");
                p.conscious=conscious!=0; p.breathing=breathing!=0;p.needsSurgery=surgical!=0;p.timestamp=now();
                if(p.needsSurgery) { std::cout<<"Surgical deadline in minutes: "; if(!(std::cin>>p.criticalTimeRemaining) || p.criticalTimeRemaining<0) throw std::invalid_argument("Invalid deadline"); }
                auto r=ai.evaluate(p);
                if(records.searchByID(p.id)) throw std::invalid_argument("Duplicate ID");
                if(p.esiLevel>=4 && !p.needsSurgery && clinic.isFull()) throw std::runtime_error("Clinic full");
                records.insertPatient(p);
                if(p.esiLevel<=3 || p.needsSurgery) calls.insert(p);
                else {clinic.enqueue(p); records.updatePatientStatus(p.id,OUTPATIENT);}
                std::cout<<"ESI "<<r.esiLevel<<", score "<<r.priorityScore<<", ML "<<ml.predictRisk(p)<<"\n"<<r.instructions<<"\n";
            } else if(choice==2) {
                if(calls.isEmpty()) {std::cout<<"No pending calls.\n";continue;}
                auto p=calls.popCritical(); int vehicle=calls.dispatchAmbulance(fleet,2,p);
                if(vehicle<0) {calls.insert(p);std::cout<<"No available ambulance; call kept waiting.\n";continue;}
                if(p.needsSurgery) {surgery.insertORPatient(p);p.status=IN_OR;}
                else {er.insertERPatient(p);p.status=IN_ER;}
                *records.searchByID(p.id)=p;
                std::cout<<"Patient "<<p.id<<" assigned ambulance "<<vehicle<<"; simulated arrival completed.\n";
            } else if(choice==3) {
                std::cout<<"Patient ID: "; if(!(std::cin>>id)) throw std::invalid_argument("Invalid ID");
                auto p=records.searchByID(id); if(!p) std::cout<<"Not found.\n";
                else std::cout<<p->name<<", ESI "<<p->esiLevel<<", status "<<p->status<<" (0 waiting, 1 ER, 2 OR, 3 clinic, 4 discharged)\n";
            } else if(choice==4) {
                std::cout<<"Clinic patient ID: "; if(!(std::cin>>id)) throw std::invalid_argument("Invalid ID");
                auto p=clinic.escalatePatientStatus(id,er);*records.searchByID(id)=p;
                std::cout<<"Simulated deterioration: patient moved to ER, ESI 1.\n";
            } else if(choice>=5 && choice<=7) {
                auto p=choice==5?er.popNextERPatient():choice==6?surgery.popNextORPatient():clinic.dequeue();
                records.updatePatientStatus(p.id,DISCHARGED);std::cout<<"Served patient "<<p.id<<".\n";
            } else if(choice==8) {
                std::cout<<"Ambulance ID (1 or 2): "; if(!(std::cin>>id) || id<1 || id>2) throw std::invalid_argument("Invalid ambulance");
                fleet[id-1].isAvailable=true;
            } else std::cout<<"Unknown menu choice.\n";
        } catch(const std::exception& e) {
            std::cout<<e.what()<<"\n";
            if(std::cin.fail()) { if(std::cin.eof()) return; std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n'); }
        }
    }
}
}
int main(int argc,char** argv) {
    std::cout<<"NeuroMed - educational simulation\n";
    if(argc>1 && std::string(argv[1])=="--demo") demo(); else interactive();
}
