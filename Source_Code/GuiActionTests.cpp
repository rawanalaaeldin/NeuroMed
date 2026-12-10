#define main neuromed_gui_entry_for_tests
#include "gui_main.cpp"
#undef main
#include <iostream>
static void require(bool ok,const char* msg) { if(!ok) throw std::runtime_error(msg); }
int main() {
 try {
  App a; a.fId="9001"; a.fName="GUI_Test"; a.fHr="130"; a.fBp="85"; a.fSpo2="91"; a.fPain="8";
  doRegister(a); require(a.records.size()==1 && a.calls.getSize()==1,"registration");
  require(a.records.searchByID(9001)->priorityScore==66,"AI score");
  doDispatch(a); auto rec=a.records.searchByID(9001);
  require(rec->status==IN_ER && rec->assignedAmbulanceID>0 && g_er.size()==1,"dispatch record sync");
  a.srchId="9001"; doSearch(a); require(a.srchResult.find("Ambulance: #")!=std::string::npos,"search assignment");
  doTreatER(a); require(a.records.searchByID(9001)->status==DISCHARGED,"ER discharge");
  doClear(a); a.fId="9002";a.fName="Clinic_Test";doRegister(a);
  require(a.records.searchByID(9002)->status==OUTPATIENT,"clinic routing");
  a.escId="9002";doEscalate(a);rec=a.records.searchByID(9002);
  require(rec->status==IN_ER && rec->esiLevel==1 && rec->priorityScore>=80 && !rec->conscious,"escalation record sync");
  doClear(a);a.fId="-1";a.fName="Bad";doRegister(a);require(a.records.size()==2 && a.regLvl==2,"invalid ID");
  doClear(a);a.fId="9003";a.fName="Surgery_Test";a.fSurgery=true;a.fSurgTime="30";doRegister(a);doDispatch(a);
  require(a.records.searchByID(9003)->status==IN_OR,"surgery route");
  doTreatOR(a);require(a.records.searchByID(9003)->status==DISCHARGED,"OR discharge");
  std::cout<<"PASS: GUI registration, AI, dispatch, search, clinic, escalation, validation and surgery actions\n";
 } catch(const std::exception& e) { std::cerr<<e.what()<<"\n";return 1; }
}
