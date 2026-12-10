#include "AI_Checker.h"
#include "ML_Model.h"
#include "HospitalSearch.h"
#include "InternalQueues.h"
#include "AmbulanceHeap.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#ifdef _MSC_VER
#include <crtdbg.h>
#endif
namespace {
int checks=0;
void check(bool ok,const char* name) { ++checks; if(!ok) throw std::runtime_error(name); }
template<class F> void throws(F f,const char* name) { bool caught=false; try{f();}catch(const std::exception&){caught=true;}check(caught,name); }
PatientRecord patient(int id,double score=0,long long time=0) { PatientRecord p;p.id=id;p.priorityScore=score;p.timestamp=time;return p; }
void aiTests() {
 AISymptomChecker ai; PatientRecord p; auto r=ai.evaluate(p);
 check(r.priorityScore==0 && r.esiLevel==5,"default ESI5");
 p.heartRate=130;p.systolicBP=85;p.spo2=91;p.painLevel=8;r=ai.evaluate(p);
 check(r.priorityScore==66 && r.esiLevel==2 && r.level==HIGH,"guide example 66/2");
 p=PatientRecord();p.conscious=false;r=ai.evaluate(p);
 check(r.priorityScore==80 && r.esiLevel==1,"unconscious override");
 check(r.instructions.find("Recovery position")!=std::string::npos && r.instructions.find("CPR scenario")==std::string::npos,"unconscious breathing instructions");
 p=PatientRecord();p.breathing=false;r=ai.evaluate(p);check(r.esiLevel==1 && r.priorityScore>=80,"not breathing override");
 check(r.instructions.find("CPR scenario")!=std::string::npos,"CPR branch");
 for(int hr : {0,-1}) {p=PatientRecord();p.heartRate=hr;r=ai.evaluate(p);check(r.esiLevel==1 && r.priorityScore>=80,"no pulse override");}
 p=PatientRecord();p.spo2=84;check(ai.evaluate(p).esiLevel==1,"oxygen override");
 p=PatientRecord();p.painLevel=50;check(ai.calculatePriorityScore(p)==20,"pain upper clamp");
 p.painLevel=-5;check(ai.calculatePriorityScore(p)==0,"pain lower clamp");
 p=PatientRecord();ai.generateCPRInstructions(p);check(p.priorityScore==0 && p.esiLevel==5,"report does not modify original");
 for(int s : {0,19,20,39,40,59,60,79,80,100}) { int expected=s>=80?1:s>=60?2:s>=40?3:s>=20?4:5;check(ai.calculateESI(s,p)==expected,"ESI boundaries"); }
 for(int hr : {39,40,49,50,59,60,100,101,120,121,140,141}) {
  p=PatientRecord();p.heartRate=hr;int expected=(hr<40 || hr>140)?25:(hr<50 || hr>120)?18:(hr<60 || hr>100)?8:0;
  check(ai.calculatePriorityScore(p)==expected,"heart rate boundary");
 }
 for(int bp : {69,70,89,90,99,100,140,141,180,181,200,201}) {
  p=PatientRecord();p.systolicBP=bp;int expected=(bp<70 || bp>200)?25:(bp<90 || bp>180)?20:(bp<100 || bp>140)?8:0;
  check(ai.calculatePriorityScore(p)==expected,"BP boundary");
 }
 for(int oxygen : {84,85,89,90,94,95}) {p=PatientRecord();p.spo2=oxygen;check(ai.calculatePriorityScore(p)==(oxygen<85?30:oxygen<90?25:oxygen<95?12:0),"oxygen boundary");}
 p=PatientRecord();p.heartRate=150;p.systolicBP=65;p.spo2=82;p.painLevel=9;p.conscious=false;
 check(ai.evaluate(p).priorityScore==98,"critical guide 98");
 p=PatientRecord();p.heartRate=110;p.systolicBP=150;p.spo2=92;p.painLevel=6;
 check(ai.evaluate(p).priorityScore==40 && p.esiLevel==3,"moderate guide 40");
}
void mlTests() {
 MLRiskModel ml;PatientRecord p;p.age=45;p.heartRate=130;p.systolicBP=85;p.spo2=91;p.painLevel=8;
 check(std::abs(ml.predictRisk(p)-0.914)<0.002,"ML guide probability");
 check(ml.isHighRisk(p) && std::abs(ml.riskScore(p)-100*ml.predictRisk(p))<1e-10,"ML helpers");
 p=PatientRecord();double unknown=ml.predictRisk(p);p.age=40;check(ml.predictRisk(p)==unknown,"unknown age");
 p.age=1;check(ml.predictRisk(p)>unknown,"infant feature");p.age=65;check(ml.predictRisk(p)>unknown,"elderly feature");
 p.heartRate=std::numeric_limits<int>::min();p.systolicBP=std::numeric_limits<int>::max();p.spo2=std::numeric_limits<int>::min();
 check(std::isfinite(ml.predictRisk(p)) && ml.predictRisk(p)<=1,"extreme ML inputs");
}
void hashTests() {
 HospitalSearch h;check(!h.searchByID(999),"missing hash");
 for(int i=0;i<100;++i){auto p=patient(1+i*101);p.nationalID="N"+std::to_string(i);check(h.insertPatient(p),"collision insert");}
 check(h.longestChain()==100 && h.size()==100,"heavy collisions");
 for(int i=0;i<100;++i) check(h.searchByID(1+i*101)->nationalID=="N"+std::to_string(i),"collision retrieval");
 check(!h.insertPatient(patient(1)),"duplicate ID");auto duplicate=patient(2);duplicate.nationalID="N0";check(!h.insertPatient(duplicate),"duplicate national ID");
 check(h.searchByNationalID("N50")->id==5051,"national lookup");
 check(h.updatePatientStatus(1,IN_ER) && h.searchByID(1)->status==IN_ER,"status update");
 check(!h.updatePatientStatus(2,IN_ER) && !h.removePatient(2),"missing updates");
 check(h.removePatient(1) && h.removePatient(5051) && h.removePatient(10000),"chain tail middle head removal");
 check(!h.searchByNationalID("N50") && !h.searchByNationalID("N0") && !h.searchByNationalID("N99"),"secondary index removal");
 check(h.insertPatient(patient(-1)) && h.searchByID(-1),"negative ID hashing");
}
void heapTests() {
 AmbulanceMaxHeap h;check(h.popCritical().id==-1,"empty ambulance sentinel");
 h.insert(patient(9,50,2));h.insert(patient(2,80,3));h.insert(patient(7,80,1));h.insert(patient(1,80,1));
 check(h.popCritical().id==7 && h.popCritical().id==1 && h.popCritical().id==2,"timestamp and stable FIFO");
 check(h.popCritical().id==9 && h.isEmpty(),"priority order");
 for(int i=0;i<1000;++i)h.insert(patient(i,i%101,i));
 double prev=101;while(!h.isEmpty()){auto p=h.popCritical();check(p.priorityScore<=prev,"heap resize and ordering");prev=p.priorityScore;}
 ERMaxHeap er;throws([&]{er.popNextERPatient();},"empty ER");
 er.insertERPatient(patient(1,50));er.insertERPatient(patient(2,80));er.insertERPatient(patient(3,80));
 check(er.popNextERPatient().id==2 && er.popNextERPatient().id==3,"ER stable priority");
 check(er.removePatient(1) && er.isEmpty() && !er.removePatient(1),"last ER removal");
 for(int i=0;i<50;++i)er.insertERPatient(patient(i,i));
 auto p=er.getPatientById(0);p.priorityScore=100;check(er.updatePatient(p) && er.popNextERPatient().id==0,"priority increase");
 p=er.getPatientById(49);p.priorityScore=-1;er.updatePatient(p);check(er.popNextERPatient().id==48,"priority decrease");
 throws([&]{er.getPatientById(999);},"missing ER");
 ORMaxHeap op;throws([&]{op.popNextORPatient();},"empty OR");
 p=patient(1,90);p.criticalTimeRemaining=360;op.insertORPatient(p);
 p=patient(2,10);p.criticalTimeRemaining=30;op.insertORPatient(p);
 p=patient(3,80);p.criticalTimeRemaining=30;op.insertORPatient(p);
 check(op.popNextORPatient().id==3 && op.popNextORPatient().id==2 && op.popNextORPatient().id==1,"OR deadline then severity");
}
void queueTests() {
 throws([]{CircularOutpatientQueue q(0);},"zero capacity");throws([]{CircularOutpatientQueue q(-2);},"negative capacity");
 CircularOutpatientQueue q(3);ERMaxHeap er;throws([&]{q.dequeue();},"empty clinic");
 q.enqueue(patient(1));q.enqueue(patient(2));q.enqueue(patient(3));check(q.isFull() && !q.enqueue(patient(4)),"full clinic");
 check(q.dequeue().id==1,"FIFO");q.enqueue(patient(4));
 auto p=q.escalatePatientStatus(3,er);check(p.id==3 && p.esiLevel==1 && p.priorityScore>=80 && p.status==IN_ER,"escalation recomputed");
 check(q.dequeue().id==2 && q.dequeue().id==4,"wrapped removal retains FIFO");
 check(er.popNextERPatient().id==3 && q.isEmpty(),"transfer once");
 q.enqueue(patient(5));throws([&]{q.escalatePatientStatus(999,er);},"missing escalation");check(q.getCount()==1,"missing escalation unchanged");
 CircularOutpatientQueue one(1);one.enqueue(patient(1));one.escalatePatientStatus(1,er);check(one.isEmpty() && one.enqueue(patient(2)),"singleton reuse");
}
void graphDispatchTests() {
 throws([]{RoadGraph bad(0);},"invalid graph");RoadGraph g(5);g.addRoad(0,1,3);g.addRoad(1,2,2);g.addRoad(0,2,10);g.addRoad(2,3,0);
 g.addRoad(0,0,0);g.addRoad(0,1,8);
 check(g.shortestDistance(0,2)==5 && g.shortestDistance(2,0)==5,"Dijkstra detour");check(g.shortestDistance(0,0)==0,"self distance");
 check(!std::isfinite(g.shortestDistance(0,4)),"unreachable");
 throws([&]{g.addRoad(0,1,-1);},"negative road");throws([&]{g.addRoad(0,1,std::numeric_limits<double>::quiet_NaN());},"NaN road");throws([&]{g.shortestDistance(-1,2);},"invalid vertex");
 AmbulanceMaxHeap heap;Ambulance a[3];for(int i=0;i<3;++i){a[i].ambulanceID=i+1;a[i].isAvailable=true;a[i].currentX=i+1;a[i].roadNode=i+1;}
 a[1].isAdvancedLifeSupport=true;auto p=patient(1);p.esiLevel=1;
 check(heap.dispatchAmbulance(a,3,p)==2 && !a[1].isAvailable,"ALS preference");
 check(heap.dispatchAmbulance(a,3,p)==1,"BLS fallback");check(heap.dispatchAmbulance(a,3,p)==3,"remaining vehicle");
 check(heap.dispatchAmbulance(a,3,p)==-1 && heap.dispatchAmbulance(nullptr,0,p)==-1,"no vehicles");
 a[0].isAvailable=true;a[1].isAvailable=true;a[1].roadNode=4;
 check(heap.dispatchAmbulance(a,3,p,g)==1,"unreachable ALS fallback");
 check(heap.dispatchAmbulance(a,3,p,g)==-1,"no reachable vehicles");
 check(heap.calculateDistance(0,0,3,4)==5,"Euclidean distance");
}
}
int main() {
#ifdef _MSC_VER
 auto flags=_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG);_CrtSetDbgFlag(flags | _CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
 _CrtMemState before,after,difference;_CrtMemCheckpoint(&before);
#endif
 try {aiTests();mlTests();hashTests();heapTests();queueTests();graphDispatchTests();}
 catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<" checks: "<<e.what()<<"\n";return 1;}
#ifdef _MSC_VER
 _CrtMemCheckpoint(&after);
 if(_CrtMemDifference(&difference,&before,&after)){_CrtMemDumpStatistics(&difference);std::cerr<<"Memory balance failed\n";return 2;}
#endif
 std::cout<<"PASS: "<<checks<<" checks across AI, ML, hash, heaps, clinic, roads and dispatch.\n";
}
