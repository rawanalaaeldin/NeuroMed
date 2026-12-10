// ============================================================
// gui_main.cpp  –  NeuroMed SFML GUI
// Full professional interface connected to ALL original modules.
// Build: see CMakeLists_GUI.txt
// Requires: SFML 2.6, C++17
// ============================================================

#include "AI_Checker.h"
#include "ML_Model.h"
#include "HospitalSearch.h"
#include "InternalQueues.h"
#include "AmbulanceHeap.h"
#include "RoadGraph.h"
#include "SharedEntities.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// ─────────────────────────────────────────────────────────────
// Colour palette
// ─────────────────────────────────────────────────────────────
namespace C {
    const sf::Color navy     { 15,  45,  82};
    const sf::Color navyLt   { 26,  63, 114};
    const sf::Color sky      { 46, 127, 214};
    const sf::Color white    {255, 255, 255};
    const sf::Color offWhite {245, 247, 250};
    const sf::Color border   {208, 216, 228};
    const sf::Color text     { 26,  31,  46};
    const sf::Color textDim  { 90, 100, 120};
    const sf::Color panel    {238, 242, 247};
    const sf::Color good     { 30, 132,  73};
    const sf::Color critical {192,  57,  43};
    const sf::Color high     {230, 126,  34};
    const sf::Color medium   { 41, 128, 185};
    const sf::Color logBg    { 10,  22,  40};
}

static sf::Color esiFg(int e){
    switch(e){ case 1:return C::critical; case 2:return C::high;
               case 3:return C::medium;   default:return C::good; }
}
static sf::Color esiBg(int e){
    switch(e){ case 1:return {253,235,234}; case 2:return {254,243,230};
               case 3:return {235,245,251}; default:return {234,250,241}; }
}
static const char* esiBadge(int e){
    switch(e){ case 1:return "ESI-1 CRITICAL"; case 2:return "ESI-2 HIGH";
               case 3:return "ESI-3 MEDIUM";   case 4:return "ESI-4 LOW";
               default:return "ESI-5 ROUTINE"; }
}
static const char* statusStr(Status s){
    switch(s){ case WAITING:return "Waiting"; case IN_ER:return "ER";
               case IN_OR:return "OR";  case OUTPATIENT:return "Clinic";
               case DISCHARGED:return "Discharged"; default:return "?"; }
}

// ─────────────────────────────────────────────────────────────
// Activity log (global)
// ─────────────────────────────────────────────────────────────
struct LogEntry { std::string msg; int lvl; }; // 0=info 1=ok 2=warn 3=err
static std::vector<LogEntry> g_log;
static void logMsg(const std::string& m, int lvl=0){
    char buf[10]; auto t=std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local,&t);
#else
    localtime_r(&t,&local);
#endif
    std::strftime(buf,sizeof(buf),"%H:%M:%S",&local);
    g_log.push_back({"["+std::string(buf)+"] "+m, lvl});
    if(g_log.size()>300) g_log.erase(g_log.begin());
}

// Shadow vectors (synced after every state change)
static std::vector<PatientRecord> g_all, g_calls, g_er, g_orQ, g_clinic;

// ─────────────────────────────────────────────────────────────
// Primitive draw helpers
// ─────────────────────────────────────────────────────────────
static void rect(sf::RenderWindow& w, float x,float y,float wd,float ht,
                 sf::Color fill, sf::Color stroke={0,0,0,0}, float sw=0){
    sf::RectangleShape r({wd,ht}); r.setPosition(x,y); r.setFillColor(fill);
    if(sw>0){r.setOutlineColor(stroke);r.setOutlineThickness(sw);}
    w.draw(r);
}
static void txt(sf::RenderWindow& w, const sf::Font& f, const std::string& s,
                float x,float y, unsigned sz, sf::Color col, bool bold=false){
    sf::Text t; t.setFont(f); t.setString(s); t.setCharacterSize(sz);
    t.setFillColor(col); t.setPosition(x,y);
    if(bold) t.setStyle(sf::Text::Bold);
    w.draw(t);
}
static float textW(const sf::Font& f, const std::string& s, unsigned sz){
    sf::Text t; t.setFont(f); t.setString(s); t.setCharacterSize(sz);
    return t.getLocalBounds().width;
}
// clip string to maxW pixels
static std::string clip(const sf::Font& f, const std::string& s, unsigned sz, float maxW){
    std::string cur=s;
    while(!cur.empty() && textW(f,cur,sz)>maxW) cur.pop_back();
    return cur;
}

// ─────────────────────────────────────────────────────────────
// Application state
// ─────────────────────────────────────────────────────────────
struct App {
    // Systems
    AISymptomChecker          ai;
    MLRiskModel               ml;
    HospitalSearch            records;
    AmbulanceMaxHeap          calls;
    ERMaxHeap                 er;
    ORMaxHeap                 orQ;
    CircularOutpatientQueue   clinic{100};
    RoadGraph                 roads{6};
    Ambulance                 fleet[4];
    unsigned long long        nextOrder{0};

    // UI state
    int  tab{0};          // 0=dash 1=register 2=dispatch 3=patients 4=search
    int  focus{-1};       // which textbox has keyboard focus

    // Register form
    std::string fId, fName, fNid;
    std::string fAge{"30"}, fHr{"75"}, fBp{"120"}, fSpo2{"98"}, fPain{"0"};
    bool        fConscious{true}, fBreathing{true}, fSurgery{false};
    std::string fSurgTime{"1440"};
    std::string regResult; int regLvl{0}; // 0=none 1=ok 2=err

    // Dispatch helpers
    std::string escId, relId;

    // Search
    std::string srchId, srchResult;

    App(){
        // road graph
        roads.addRoad(0,1,2); roads.addRoad(1,2,3); roads.addRoad(2,3,2);
        roads.addRoad(3,4,2); roads.addRoad(4,5,2); roads.addRoad(5,0,4);
        roads.addRoad(0,3,6);
        // fleet
        for(int i=0;i<4;++i){
            fleet[i].ambulanceID=i+1;
            fleet[i].driverName ="Driver "+std::to_string(i+1);
            fleet[i].isAvailable=true;
            fleet[i].currentX   =i*3.0; fleet[i].currentY=i*2.0;
            fleet[i].isAdvancedLifeSupport=(i%2==1);
            fleet[i].roadNode   =i%6;
        }
    }
};

// ─────────────────────────────────────────────────────────────
// Sync shadow vectors from g_all
// ─────────────────────────────────────────────────────────────
static void sync(){
    g_calls.clear(); g_er.clear(); g_orQ.clear(); g_clinic.clear();
    for(auto& p:g_all){
        switch(p.status){
            case WAITING:    g_calls.push_back(p);  break;
            case IN_ER:      g_er.push_back(p);     break;
            case IN_OR:      g_orQ.push_back(p);    break;
            case OUTPATIENT: g_clinic.push_back(p); break;
            default: break;
        }
    }
    auto byScore=[](const PatientRecord&a,const PatientRecord&b){
        return a.priorityScore>b.priorityScore;};
    std::sort(g_calls.begin(), g_calls.end(), byScore);
    std::sort(g_er.begin(),    g_er.end(),    byScore);
    std::sort(g_orQ.begin(),   g_orQ.end(),
        [](const PatientRecord&a,const PatientRecord&b){
            return a.criticalTimeRemaining<b.criticalTimeRemaining;});
}
static void updShadow(const PatientRecord& p){
    for(auto& s:g_all) if(s.id==p.id){s=p;return;}
}
static long long nowUs(){
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ─────────────────────────────────────────────────────────────
// Action logic
// ─────────────────────────────────────────────────────────────
static void doRegister(App& a){
    if(a.fId.empty()||a.fName.empty()){
        a.regResult="Error: Patient ID and Name are required.";
        a.regLvl=2; return;
    }
    int pid,age,hr,bp,spo2,pain; double surgT=1440.0;
    try{
        pid=std::stoi(a.fId); age=std::stoi(a.fAge);
        hr=std::stoi(a.fHr);  bp=std::stoi(a.fBp);
        spo2=std::stoi(a.fSpo2); pain=std::stoi(a.fPain);
        if(pid<=0 || age<0 || hr<0 || bp<0) throw std::invalid_argument("ID must be positive and vital signs nonnegative");
        if(spo2<0||spo2>100) throw std::invalid_argument("SpO2 must be 0-100");
        if(pain<0||pain>10)  throw std::invalid_argument("Pain must be 0-10");
        if(a.fSurgery) {
            surgT=std::stod(a.fSurgTime);
            if(!std::isfinite(surgT) || surgT<0) throw std::invalid_argument("Invalid surgical deadline");
        }
    } catch(std::exception& e){
        a.regResult="Error: "+std::string(e.what());
        a.regLvl=2; logMsg(a.regResult,3); return;
    }
    if(a.records.searchByID(pid)){
        a.regResult="Error: Patient ID "+std::to_string(pid)+" already registered.";
        a.regLvl=2; logMsg(a.regResult,3); return;
    }
    PatientRecord p;
    p.id=pid; p.name=a.fName; p.nationalID=a.fNid; p.age=age;
    p.heartRate=hr; p.systolicBP=bp; p.spo2=spo2; p.painLevel=pain;
    p.conscious=a.fConscious; p.breathing=a.fBreathing;
    p.needsSurgery=a.fSurgery; p.criticalTimeRemaining=surgT;
    p.timestamp=nowUs(); p.queueOrder=a.nextOrder++;

    AIReport rep = a.ai.evaluate(p);
    double   risk= a.ml.predictRisk(p)*100.0;

    if(p.esiLevel>=4 && !p.needsSurgery && a.clinic.isFull()) {
        a.regResult="Error: Outpatient clinic is full."; a.regLvl=2; return;
    }
    if(!a.records.insertPatient(p)){
        a.regResult="Error: Insert failed (duplicate National ID?).";
        a.regLvl=2; return;
    }
    g_all.push_back(p);

    if(p.esiLevel<=3 || p.needsSurgery){
        a.calls.insert(p);
        a.records.updatePatientStatus(pid,WAITING);
    } else {
        if(a.clinic.isFull()){
            a.regResult="Error: Outpatient clinic is full.";
            a.regLvl=2; return;
        }
        a.clinic.enqueue(p);
        a.records.updatePatientStatus(pid,OUTPATIENT);
        for(auto& s:g_all) if(s.id==pid){s.status=OUTPATIENT;break;}
    }
    std::ostringstream ss;
    ss<<std::fixed<<std::setprecision(1);
    ss<<"Registered: "<<p.name<<" (ID "<<pid<<")  "
      <<esiBadge(rep.esiLevel)<<"  Score:"<<(int)rep.priorityScore
      <<"  ML Risk:"<<risk<<"%\n"<<rep.instructions;
    a.regResult=ss.str(); a.regLvl=1;
    logMsg("Registered: "+p.name+" | "+esiBadge(rep.esiLevel)
           +" | Score "+std::to_string((int)rep.priorityScore),1);
    sync();
}
static void doClear(App& a){
    a.fId=a.fName=a.fNid="";
    a.fAge="30";a.fHr="75";a.fBp="120";a.fSpo2="98";a.fPain="0";
    a.fConscious=a.fBreathing=true; a.fSurgery=false; a.fSurgTime="1440";
    a.regResult=""; a.regLvl=0;
}
static void doDispatch(App& a){
    if(a.calls.isEmpty()){logMsg("No pending calls.",2);return;}
    PatientRecord p=a.calls.popCritical();
    int vid=a.calls.dispatchAmbulance(a.fleet,4,p,a.roads);
    if(vid<0){a.calls.insert(p);logMsg("No ambulance available.",2);return;}
    if(p.needsSurgery){
        a.orQ.insertORPatient(p);
        p.status=IN_OR; *a.records.searchByID(p.id)=p;
        for(auto& s:g_all) if(s.id==p.id){s.status=IN_OR;s.assignedAmbulanceID=vid;break;}
        logMsg("Dispatched "+p.name+" → OR | Amb #"+std::to_string(vid),1);
    } else {
        a.er.insertERPatient(p);
        p.status=IN_ER; *a.records.searchByID(p.id)=p;
        for(auto& s:g_all) if(s.id==p.id){s.status=IN_ER;s.assignedAmbulanceID=vid;break;}
        logMsg("Dispatched "+p.name+" → ER | Amb #"+std::to_string(vid),1);
    }
    sync();
}
static void doTreatER(App& a){
    if(a.er.isEmpty()){logMsg("ER queue empty.",2);return;}
    PatientRecord p=a.er.popNextERPatient();
    a.records.updatePatientStatus(p.id,DISCHARGED);
    for(auto& s:g_all) if(s.id==p.id){s.status=DISCHARGED;break;}
    logMsg("Discharged from ER: "+p.name,1); sync();
}
static void doTreatOR(App& a){
    if(a.orQ.isEmpty()){logMsg("OR queue empty.",2);return;}
    PatientRecord p=a.orQ.popNextORPatient();
    a.records.updatePatientStatus(p.id,DISCHARGED);
    for(auto& s:g_all) if(s.id==p.id){s.status=DISCHARGED;break;}
    logMsg("Discharged from OR: "+p.name,1); sync();
}
static void doClinic(App& a){
    if(a.clinic.isEmpty()){logMsg("Clinic empty.",2);return;}
    PatientRecord p=a.clinic.dequeue();
    a.records.updatePatientStatus(p.id,DISCHARGED);
    for(auto& s:g_all) if(s.id==p.id){s.status=DISCHARGED;break;}
    logMsg("Served from clinic: "+p.name,1); sync();
}
static void doEscalate(App& a){
    if(a.escId.empty()) return;
    int pid; try{pid=std::stoi(a.escId);}catch(...){logMsg("Bad escalation ID",3);return;}
    try{
        PatientRecord p=a.clinic.escalatePatientStatus(pid,a.er);
        *a.records.searchByID(pid)=p;
        for(auto& s:g_all) if(s.id==pid){s=p;s.status=IN_ER;break;}
        logMsg("Escalated "+p.name+" → ER ("+esiBadge(p.esiLevel)+")",2);
        a.escId=""; sync();
    } catch(std::exception& e){logMsg(std::string("Escalate failed: ")+e.what(),3);}
}
static void doRelease(App& a){
    if(a.relId.empty()) return;
    int aid; try{aid=std::stoi(a.relId);}catch(...){logMsg("Bad ambulance ID",3);return;}
    for(auto& amb:a.fleet) if(amb.ambulanceID==aid){
        amb.isAvailable=true;
        logMsg("Ambulance #"+std::to_string(aid)+" released.",1);
        a.relId=""; return;
    }
    logMsg("Ambulance #"+std::to_string(aid)+" not found.",3);
}
static void doSearch(App& a){
    if(a.srchId.empty()) return;
    int pid; try{pid=std::stoi(a.srchId);}catch(...){a.srchResult="Invalid ID.";return;}
    PatientRecord* p=a.records.searchByID(pid);
    if(!p){a.srchResult="Not found: no patient with ID "+a.srchId;return;}
    std::ostringstream ss; ss<<std::fixed<<std::setprecision(1);
    ss<<"Patient Found\n";
    ss<<"ID: "<<p->id<<"    Name: "<<p->name<<"    Age: "<<p->age<<"\n";
    ss<<"National ID: "<<(p->nationalID.empty()?"—":p->nationalID)<<"\n";
    ss<<esiBadge(p->esiLevel)
      <<"  |  Priority Score: "<<(int)p->priorityScore
      <<"  |  ML Risk: "<<(a.ml.predictRisk(*p)*100.0)<<"%\n";
    ss<<"Vitals — HR: "<<p->heartRate<<" bpm  BP: "<<p->systolicBP
      <<" mmHg  SpO2: "<<p->spo2<<"%  Pain: "<<p->painLevel<<"/10\n";
    ss<<"Conscious: "<<(p->conscious?"Yes":"No")
      <<"  |  Breathing: "<<(p->breathing?"Yes":"No")
      <<"  |  Surgery: "<<(p->needsSurgery?"Yes":"No")<<"\n";
    ss<<"Status: "<<statusStr(p->status);
    if(p->assignedAmbulanceID>0) ss<<"  |  Ambulance: #"<<p->assignedAmbulanceID;
    a.srchResult=ss.str();
}

// ─────────────────────────────────────────────────────────────
// UI helper: button
// ─────────────────────────────────────────────────────────────
struct Btn {
    sf::FloatRect r; std::string lbl; bool danger{false};
    bool hit(sf::Vector2f p) const{return r.contains(p);}
    void draw(sf::RenderWindow& w,const sf::Font& f,sf::Vector2f mouse) const{
        sf::Color bg=danger?C::critical:C::navy;
        sf::Color hv=danger?sf::Color{160,40,30}:C::sky;
        rect(w,r.left,r.top,r.width,r.height, r.contains(mouse)?hv:bg);
        float tw=textW(f,lbl,12);
        txt(w,f,lbl, r.left+(r.width-tw)/2.f, r.top+(r.height-14.f)/2.f, 12, C::white, true);
    }
};

// ─────────────────────────────────────────────────────────────
// UI helper: textbox (stateless draw — focus managed by App)
// ─────────────────────────────────────────────────────────────
static void drawBox(sf::RenderWindow& w,const sf::Font& f,
                    sf::FloatRect r, const std::string& val,
                    bool focused, const std::string& ph=""){
    rect(w,r.left,r.top,r.width,r.height,
         focused?C::white:C::offWhite,
         focused?C::sky:C::border, 1.5f);
    bool empty=val.empty();
    std::string display=empty?ph:val;
    std::string cl=clip(f,display,12,r.width-10.f);
    txt(w,f,cl, r.left+6.f, r.top+(r.height-14.f)/2.f, 12,
        empty?C::textDim:C::text);
    if(focused){
        sf::RectangleShape cur({1.5f,r.height-8.f});
        cur.setFillColor(C::text);
        cur.setPosition(r.left+6.f+textW(f,val,12)+1.f, r.top+4.f);
        w.draw(cur);
    }
}

// ─────────────────────────────────────────────────────────────
// Patient table
// ─────────────────────────────────────────────────────────────
static void tableHeader(sf::RenderWindow& w,const sf::Font& f,
                        float x,float y,float wd){
    rect(w,x,y,wd,24.f,C::navyLt);
    struct Col{const char* h;float w;};
    Col cols[]={{"ID",44},{"Name",130},{"Age",36},{"ESI",120},{"Score",56},{"Status",0}};
    float cx=x+8.f;
    for(auto& c:cols){
        txt(w,f,c.h,cx,y+5.f,10,C::white,true);
        cx+=(c.w>0?c.w:wd-(cx-x)-8.f);
    }
}
static void tableRow(sf::RenderWindow& w,const sf::Font& f,
                     const PatientRecord& p,float x,float y,float wd,bool alt){
    rect(w,x,y,wd,22.f, alt?sf::Color{248,250,253}:C::white);
    rect(w,x,y,4.f,22.f,esiFg(p.esiLevel));

    auto cell=[&](const std::string& s,float cx,float maxW){
        txt(w,f,clip(f,s,10,maxW),cx,y+5.f,10,C::text);
    };
    float cx=x+12.f;
    cell(std::to_string(p.id),              cx,40.f);  cx+=44.f;
    cell(p.name,                             cx,126.f); cx+=130.f;
    cell(std::to_string(p.age),             cx,32.f);  cx+=36.f;
    // ESI badge pill
    {
        std::string badge=esiBadge(p.esiLevel);
        sf::Color fc=esiFg(p.esiLevel), bc=esiBg(p.esiLevel);
        rect(w,cx,y+3.f,116.f,15.f,bc,fc,1.f);
        txt(w,f,badge,cx+4.f,y+4.f,9,fc,true);
        cx+=120.f;
    }
    std::ostringstream sc; sc<<(int)p.priorityScore;
    cell(sc.str(),cx,52.f); cx+=56.f;
    cell(statusStr(p.status),cx,wd-(cx-x)-8.f);
}

// ─────────────────────────────────────────────────────────────
// Queue box
// ─────────────────────────────────────────────────────────────
static void queueBox(sf::RenderWindow& w,const sf::Font& f,
                     const std::string& title,
                     const std::vector<PatientRecord>& rows,
                     float x,float y,float wd,float ht){
    rect(w,x,y,wd,ht,C::white,C::border,1.f);
    rect(w,x,y,wd,24.f,C::navy);
    txt(w,f,title,x+8.f,y+5.f,11,C::white,true);
    // count badge
    std::string cnt=std::to_string(rows.size());
    float bw=std::max(22.f,textW(f,cnt,10)+10.f);
    rect(w,x+wd-bw-4.f,y+4.f,bw,16.f,C::sky);
    txt(w,f,cnt,x+wd-bw+2.f,y+5.f,10,C::white,true);

    if(rows.empty()){txt(w,f,"(empty)",x+8.f,y+32.f,10,C::textDim);return;}
    tableHeader(w,f,x,y+24.f,wd);
    float ry=y+48.f; int i=0;
    for(auto& p:rows){
        if(ry+22.f>y+ht) break;
        tableRow(w,f,p,x,ry,wd,i++%2);
        ry+=22.f;
    }
}

// ─────────────────────────────────────────────────────────────
// Activity log panel
// ─────────────────────────────────────────────────────────────
static void logPanel(sf::RenderWindow& w,const sf::Font& f,
                     float x,float y,float wd,float ht){
    rect(w,x,y,wd,ht,C::logBg);
    rect(w,x,y,wd,24.f,C::navy);
    txt(w,f,"Activity Log",x+8.f,y+6.f,11,C::white,true);
    sf::Color cols[]={sf::Color{168,216,234},{107,203,119},{255,209,102},{239,100,100}};
    float ry=y+ht-16.f;
    for(int i=(int)g_log.size()-1; i>=0&&ry>y+26.f; --i){
        int lvl=std::max(0,std::min(3,g_log[i].lvl));
        txt(w,f,clip(f,g_log[i].msg,10,wd-12.f),x+6.f,ry,10,cols[lvl]);
        ry-=15.f;
    }
}

// ─────────────────────────────────────────────────────────────
// Stat tile
// ─────────────────────────────────────────────────────────────
static void tile(sf::RenderWindow& w,const sf::Font& f,
                 float x,float y,float wd,float ht,
                 const std::string& val,const std::string& lbl,sf::Color bg){
    rect(w,x,y,wd,ht,bg);
    float vw=textW(f,val,30);
    txt(w,f,val,x+(wd-vw)/2.f,y+8.f,30,C::white,true);
    float lw=textW(f,lbl,10);
    txt(w,f,lbl,x+(wd-lw)/2.f,y+ht-18.f,10,sf::Color{184,204,228});
}

// ─────────────────────────────────────────────────────────────
// Tab bar
// ─────────────────────────────────────────────────────────────
static const char* TABS[]={"Dashboard","Register","Dispatch","Patients","Search"};
static void tabBar(sf::RenderWindow& w,const sf::Font& f,int active){
    for(int i=0;i<5;++i){
        rect(w,i*160.f,50.f,158.f,36.f, i==active?C::sky:C::navyLt);
        txt(w,f,TABS[i],i*160.f+16.f,60.f,12,C::white,i==active);
    }
}

// ─────────────────────────────────────────────────────────────
// Checkbox draw
// ─────────────────────────────────────────────────────────────
static void checkbox(sf::RenderWindow& w,const sf::Font& f,
                     float x,float y,bool val,const std::string& lbl){
    rect(w,x,y,16.f,16.f, val?C::sky:C::white, C::border,1.5f);
    if(val) txt(w,f,"v",x+2.f,y+1.f,11,C::white,true);
    txt(w,f,lbl,x+22.f,y+1.f,12,C::text);
}

// ─────────────────────────────────────────────────────────────
// SCREENS
// ─────────────────────────────────────────────────────────────

// ── Dashboard ────────────────────────────────────────────────
static void drawDash(sf::RenderWindow& w,const sf::Font& f,App& a,
                     std::vector<Btn>& btns,sf::Vector2f mouse){
    float W=static_cast<float>(w.getView().getSize().x), H=static_cast<float>(w.getView().getSize().y), top=90.f;

    // stat tiles
    int free=0; for(auto& amb:a.fleet) if(amb.isAvailable) ++free;
    struct TDef{const char* lbl;int val;sf::Color bg;};
    TDef td[]={
        {"Registered",   a.records.size(),    C::navy},
        {"Pending Calls",(int)g_calls.size(), C::critical},
        {"In ER",        (int)g_er.size(),    C::high},
        {"In OR",        (int)g_orQ.size(),   {125,60,152}},
        {"In Clinic",    (int)g_clinic.size(),C::sky},
        {"Ambulances Free",free,              C::good},
    };
    float tw=152.f,th=68.f,gap=5.f,tx=10.f;
    for(auto& t:td){
        tile(w,f,tx,top,tw,th,std::to_string(t.val),t.lbl,t.bg);
        tx+=tw+gap;
    }

    // 2x2 queue grid + log
    float qy=top+th+8.f;
    float logW=290.f;
    float qw=(W-logW-30.f)/2.f;
    float qh=(H-qy-100.f)/2.f;
    queueBox(w,f,"Call Queue",   g_calls,  10.f,         qy,         qw, qh);
    queueBox(w,f,"ER Queue",     g_er,     10.f+qw+8.f,  qy,         qw, qh);
    queueBox(w,f,"OR / Surgery", g_orQ,    10.f,         qy+qh+8.f,  qw, qh);
    queueBox(w,f,"Clinic",       g_clinic, 10.f+qw+8.f,  qy+qh+8.f,  qw, qh);
    logPanel(w,f, W-logW-8.f,   qy, logW, H-qy-10.f);

    // action buttons
    float by=H-88.f;
    struct BD{const char* l;};
    BD bd[]={"Register Patient","Dispatch Next Call","Treat ER","Treat OR","Serve Clinic"};
    float bx=10.f;
    for(auto& b:bd){
        Btn btn; btn.r={bx,by,170.f,32.f}; btn.lbl=b.l;
        btn.draw(w,f,mouse); btns.push_back(btn);
        bx+=178.f;
    }
}

// ── Register ─────────────────────────────────────────────────
// Field index mapping (for focus)
// 0=id 1=name 2=nid 3=age 4=hr 5=bp 6=spo2 7=pain 8=surgTime
static void drawRegister(sf::RenderWindow& w,const sf::Font& f,App& a,
                         std::vector<Btn>& btns,
                         std::vector<sf::FloatRect>& boxes,
                         sf::Vector2f mouse){
    float W=static_cast<float>(w.getView().getSize().x), top=90.f;
    rect(w,10.f,top,W-20.f,500.f,C::white,C::border,1.f);
    rect(w,10.f,top,W-20.f,28.f,C::navy);
    txt(w,f,"Register New Patient",20.f,top+6.f,13,C::white,true);

    float fy=top+46.f, fw=190.f, fh=26.f, gap=42.f;
    float c1=28.f, c2=c1+300.f;

    struct FD{ const char* lbl; std::string* val; float x,y; int idx; };
    FD fds[]={
        {"Patient ID *",       &a.fId,       c1,fy,        0},
        {"Full Name *",        &a.fName,     c1,fy+gap,    1},
        {"National ID",        &a.fNid,      c1,fy+gap*2,  2},
        {"Age",                &a.fAge,      c1,fy+gap*3,  3},
        {"Heart Rate (bpm)",   &a.fHr,       c2,fy,        4},
        {"Systolic BP (mmHg)", &a.fBp,       c2,fy+gap,    5},
        {"SpO2 (%)",           &a.fSpo2,     c2,fy+gap*2,  6},
        {"Pain (0-10)",        &a.fPain,     c2,fy+gap*3,  7},
    };
    for(auto& fd:fds){
        txt(w,f,fd.lbl,fd.x,fd.y-13.f,10,C::textDim);
        sf::FloatRect r{fd.x,fd.y,fw,fh};
        drawBox(w,f,r,*fd.val,a.focus==fd.idx);
        while((int)boxes.size()<=fd.idx) boxes.push_back({});
        boxes[fd.idx]=r;
    }
    // Surgery time (conditional)
    if(a.fSurgery){
        txt(w,f,"Surgical Deadline (min)",c1,fy+gap*4+8.f-13.f,10,C::textDim);
        sf::FloatRect r{c1,fy+gap*4+8.f,fw,fh};
        drawBox(w,f,r,a.fSurgTime,a.focus==8);
        if((int)boxes.size()<=8) boxes.push_back({});
        boxes[8]=r;
    }

    // Checkboxes
    float cy=fy+gap*4+14.f;
    checkbox(w,f,c2,          cy,a.fConscious,"Conscious");
    checkbox(w,f,c2+120.f,    cy,a.fBreathing,"Breathing");
    checkbox(w,f,c2+240.f,    cy,a.fSurgery,  "Needs Surgery");

    // Result box
    if(!a.regResult.empty()){
        float ry=fy+gap*5+28.f;
        sf::Color fc=a.regLvl==1?C::good:C::critical;
        sf::Color bg=a.regLvl==1?sf::Color{234,250,241}:sf::Color{253,235,234};
        rect(w,18.f,ry,W-36.f,70.f,bg,fc,1.f);
        // split into 3 lines max
        std::string s=a.regResult;
        int nl=0; float ly=ry+6.f;
        for(size_t pos=0,nxt;pos<s.size()&&nl<3;pos=nxt+1,++nl){
            nxt=s.find('\n',pos); if(nxt==std::string::npos) nxt=s.size();
            txt(w,f,clip(f,s.substr(pos,nxt-pos),10,W-50.f),26.f,ly,10,fc);
            ly+=16.f; if(nxt>=s.size()) break;
        }
    }

    // Buttons
    float by=top+464.f;
    Btn reg,clr;
    reg.r={W-220.f,by,200.f,30.f}; reg.lbl="Register Patient";
    clr.r={W-430.f,by,195.f,30.f}; clr.lbl="Clear Form";
    reg.draw(w,f,mouse); btns.push_back(reg);
    clr.draw(w,f,mouse); btns.push_back(clr);
}

// ── Dispatch ─────────────────────────────────────────────────
static void drawDispatch(sf::RenderWindow& w,const sf::Font& f,App& a,
                         std::vector<Btn>& btns,
                         std::vector<sf::FloatRect>& boxes,
                         sf::Vector2f mouse){
    float W=static_cast<float>(w.getView().getSize().x),H=static_cast<float>(w.getView().getSize().y),top=90.f;

    // action buttons
    struct BD{const char* l;};
    BD bd[]={"Dispatch Next Call","Treat ER Patient","Treat OR Patient","Serve Clinic Patient"};
    float bx=10.f,by=top+2.f;
    for(auto& b:bd){
        Btn btn; btn.r={bx,by,196.f,32.f}; btn.lbl=b.l;
        btn.draw(w,f,mouse); btns.push_back(btn);
        bx+=204.f;
    }

    // escalate row
    float ey=top+44.f;
    txt(w,f,"Escalate clinic patient ID:",10.f,ey+6.f,11,C::textDim);
    sf::FloatRect esc{220.f,ey,70.f,26.f};
    drawBox(w,f,esc,a.escId,a.focus==20);
    boxes.push_back(esc); // index 0 in dispatch boxes
    Btn escBtn; escBtn.r={300.f,ey,130.f,26.f}; escBtn.lbl="Escalate to ER";
    escBtn.draw(w,f,mouse); btns.push_back(escBtn);

    // release row
    float rly=top+80.f;
    txt(w,f,"Release ambulance ID:",10.f,rly+6.f,11,C::textDim);
    sf::FloatRect rel{200.f,rly,60.f,26.f};
    drawBox(w,f,rel,a.relId,a.focus==21);
    boxes.push_back(rel); // index 1 in dispatch boxes
    Btn relBtn; relBtn.r={270.f,rly,100.f,26.f}; relBtn.lbl="Release";
    relBtn.draw(w,f,mouse); btns.push_back(relBtn);

    // 4 queue boxes
    float qy=top+116.f;
    float qw=(W-50.f)/4.f, qh=H-qy-14.f;
    queueBox(w,f,"Call Queue",   g_calls,  10.f,           qy,qw,qh);
    queueBox(w,f,"ER Queue",     g_er,     10.f+qw+10.f,   qy,qw,qh);
    queueBox(w,f,"OR Queue",     g_orQ,    10.f+qw*2+20.f, qy,qw,qh);
    queueBox(w,f,"Clinic",       g_clinic, 10.f+qw*3+30.f, qy,qw,qh);
}

// ── All Patients ─────────────────────────────────────────────
static void drawPatients(sf::RenderWindow& w,const sf::Font& f){
    float W=static_cast<float>(w.getView().getSize().x),H=static_cast<float>(w.getView().getSize().y),top=90.f;
    txt(w,f,"Patient Registry",14.f,top+2.f,13,C::text,true);
    float th=H-top-50.f;
    rect(w,10.f,top+24.f,W-20.f,th,C::white,C::border,1.f);
    tableHeader(w,f,10.f,top+24.f,W-20.f);
    float ry=top+48.f; int i=0;
    std::vector<PatientRecord> sorted=g_all;
    std::sort(sorted.begin(),sorted.end(),
              [](const PatientRecord& a,const PatientRecord& b){return a.id<b.id;});
    for(auto& p:sorted){
        if(ry+22.f>top+24.f+th) break;
        tableRow(w,f,p,10.f,ry,W-20.f,i++%2);
        ry+=22.f;
    }
    if(sorted.empty()) txt(w,f,"No patients registered yet.",20.f,top+60.f,11,C::textDim);
}

// ── Search ───────────────────────────────────────────────────
static void drawSearch(sf::RenderWindow& w,const sf::Font& f,App& a,
                       std::vector<Btn>& btns,
                       std::vector<sf::FloatRect>& boxes,
                       sf::Vector2f mouse){
    float W=static_cast<float>(w.getView().getSize().x),top=90.f;
    rect(w,20.f,top,W-40.f,400.f,C::white,C::border,1.f);
    rect(w,20.f,top,W-40.f,28.f,C::navy);
    txt(w,f,"Patient Search",32.f,top+7.f,13,C::white,true);

    float fy=top+50.f;
    txt(w,f,"Search by Patient ID:",32.f,fy,11,C::textDim);
    sf::FloatRect r{240.f,fy-4.f,90.f,26.f};
    drawBox(w,f,r,a.srchId,a.focus==30);
    boxes.push_back(r);
    Btn btn; btn.r={340.f,fy-4.f,120.f,26.f}; btn.lbl="Find Patient";
    btn.draw(w,f,mouse); btns.push_back(btn);

    if(!a.srchResult.empty()){
        bool found=a.srchResult.find("Not found")==std::string::npos;
        sf::Color fc=found?C::good:C::critical;
        sf::Color bg=found?sf::Color{234,250,241}:sf::Color{253,235,234};
        rect(w,24.f,top+90.f,W-48.f,220.f,bg,fc,1.f);
        std::istringstream iss(a.srchResult);
        std::string line; float ly=top+100.f;
        while(std::getline(iss,line)&&ly<top+300.f){
            txt(w,f,clip(f,line,11,W-80.f),32.f,ly,11,fc); ly+=19.f;
        }
    }
}

// ─────────────────────────────────────────────────────────────
// esiColor — defined here (used in tableRow above via fwd ref)
// ─────────────────────────────────────────────────────────────
// (Already declared at file top as esiColor / esiBg / esiColor — keep consistent)
// The esiColor calls in tableRow compile because esiColor is defined before main.

// ─────────────────────────────────────────────────────────────
// main()
// ─────────────────────────────────────────────────────────────
int main(){
    sf::RenderWindow window(
        sf::VideoMode(sf::VideoMode::getDesktopMode().width * 9 / 10,
                      sf::VideoMode::getDesktopMode().height * 9 / 10),
        "NeuroMed - Emergency Medical Dispatch System",
        sf::Style::Default);
    window.setFramerateLimit(60);
    auto setLogicalView=[&](unsigned width,unsigned height) {
        if(width && height) window.setView(sf::View(sf::FloatRect(0.f,0.f,1280.f,1280.f*height/width)));
    };
    setLogicalView(window.getSize().x,window.getSize().y);

    sf::Font font;
    bool loaded=false;
    const char* fpaths[]={
        // Windows
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        // Linux
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/opentype/noto/NotoSans-Regular.ttf",
        // bundled
        "font.ttf",
        nullptr
    };
    for(int i=0;fpaths[i];++i) if(font.loadFromFile(fpaths[i])){loaded=true;break;}
    (void)loaded; // app continues even without font

    App app;
    logMsg("NeuroMed started — 4 ambulances ready.",1);

    // Preserve hit targets from the displayed frame for the next event pass.
    std::vector<Btn> btns;
    std::vector<sf::FloatRect> boxes;
    while(window.isOpen()){
        sf::Vector2f mouse=window.mapPixelToCoords(sf::Mouse::getPosition(window));
        float W=(float)window.getView().getSize().x;

        // ── Events ──────────────────────────────────────────
        sf::Event ev;
        while(window.pollEvent(ev)){
            if(ev.type==sf::Event::Closed) window.close();
            if(ev.type==sf::Event::Resized) { setLogicalView(ev.size.width,ev.size.height); btns.clear(); boxes.clear(); }

            // ── Mouse click ─────────────────────────────────
            if(ev.type==sf::Event::MouseButtonPressed &&
               ev.mouseButton.button==sf::Mouse::Left){
                sf::Vector2f mp=window.mapPixelToCoords({ev.mouseButton.x,ev.mouseButton.y});

                // Tab bar
                if(mp.y>=50.f&&mp.y<=86.f){
                    for(int i=0;i<5;++i)
                        if(mp.x>=i*160.f&&mp.x<(i+1)*160.f){
                            app.tab=i; app.focus=-1; break;
                        }
                    btns.clear(); boxes.clear();
                    continue;
                }

                // Textboxes (boxes list built during draw — use previous frame)
                for(int i=0;i<(int)boxes.size();++i)
                    if(boxes[i].contains(mp)){
                        if(app.tab==1) app.focus=i;
                        else if(app.tab==2){
                            if(i==0) app.focus=20;
                            if(i==1) app.focus=21;
                        }
                        else if(app.tab==4) app.focus=30;
                    }

                // Checkboxes (register tab only)
                if(app.tab==1){
                    float fy=90.f+46.f+42.f*4+14.f;
                    float c2=28.f+300.f;
                    if(sf::FloatRect{c2,fy,18.f,18.f}.contains(mp))       app.fConscious=!app.fConscious;
                    if(sf::FloatRect{c2+120.f,fy,18.f,18.f}.contains(mp)) app.fBreathing=!app.fBreathing;
                    if(sf::FloatRect{c2+240.f,fy,18.f,18.f}.contains(mp)) app.fSurgery=!app.fSurgery;
                }

                // Buttons (built during draw — handled after render)
                for(auto& b:btns){
                    if(!b.hit(mp)) continue;
                    std::string l=b.lbl;
                    if     (l=="Register Patient") {
                        if(app.tab==0) {app.tab=1; app.focus=-1;}
                        else doRegister(app);
                    }
                    else if(l=="Clear Form")           doClear(app);
                    else if(l=="Dispatch Next Call")   doDispatch(app);
                    else if(l=="Treat ER Patient"||l=="Treat ER")   doTreatER(app);
                    else if(l=="Treat OR Patient"||l=="Treat OR")   doTreatOR(app);
                    else if(l=="Serve Clinic Patient"||l=="Serve Clinic") doClinic(app);
                    else if(l=="Escalate to ER")       doEscalate(app);
                    else if(l=="Release")              doRelease(app);
                    else if(l=="Find Patient")         doSearch(app);
                }
            }

            // ── Keyboard ────────────────────────────────────
            if(ev.type==sf::Event::TextEntered && app.focus>=0){
                // Map focus index → string pointer
                std::string* tgt=nullptr;
                std::string* reg_map[]={
                    &app.fId,&app.fName,&app.fNid,&app.fAge,
                    &app.fHr,&app.fBp,&app.fSpo2,&app.fPain,&app.fSurgTime
                };
                if(app.tab==1 && app.focus<9)   tgt=reg_map[app.focus];
                if(app.focus==20)                tgt=&app.escId;
                if(app.focus==21)                tgt=&app.relId;
                if(app.focus==30)                tgt=&app.srchId;

                if(tgt){
                    uint32_t ch=ev.text.unicode;
                    if(ch==8 && !tgt->empty()) tgt->pop_back();
                    else if(ch>=32&&ch<127&&tgt->size()<50) *tgt+=(char)ch;
                }
            }
            if(ev.type==sf::Event::KeyPressed){
                if(ev.key.control && ev.key.code==sf::Keyboard::V) {
                    std::string* target=nullptr;
                    std::string* fields[]={&app.fId,&app.fName,&app.fNid,&app.fAge,&app.fHr,&app.fBp,&app.fSpo2,&app.fPain,&app.fSurgTime};
                    if(app.tab==1 && app.focus>=0 && app.focus<9) target=fields[app.focus];
                    else if(app.focus==20) target=&app.escId;
                    else if(app.focus==21) target=&app.relId;
                    else if(app.focus==30) target=&app.srchId;
                    if(target) for(auto c:sf::Clipboard::getString().toAnsiString())
                        if(c>=32 && c<127 && target->size()<50) *target+=c;
                }

                if(ev.key.code==sf::Keyboard::Return){
                    if(app.tab==1) doRegister(app);
                    if(app.tab==4) doSearch(app);
                }
                if(ev.key.code==sf::Keyboard::Tab && app.tab==1)
                    app.focus=(app.focus+1)%9;
                if(ev.key.code==sf::Keyboard::Escape)
                    app.focus=-1;
            }
        }

        // ── Render ──────────────────────────────────────────
        window.clear(C::offWhite);

        // Header
        rect(window,0,0,W,50.f,C::navy);
        txt(window,font,"  NeuroMed",6.f,10.f,20,C::white,true);
        txt(window,font,"Emergency Medical Dispatch Simulation",
            185.f,15.f,11,sf::Color{184,204,228});
        // mini stats in header right
        {
            int fr=0; for(auto& amb:app.fleet) if(amb.isAvailable) ++fr;
            std::ostringstream hs;
            hs<<"Registered: "<<app.records.size()
              <<"   Calls: "<<g_calls.size()
              <<"   ER: "<<g_er.size()
              <<"   Amb: "<<fr<<"/4";
            float sw=textW(font,hs.str(),10);
            txt(window,font,hs.str(),W-sw-14.f,18.f,10,sf::Color{184,204,228});
        }

        tabBar(window,font,app.tab);

        // Clear per-frame lists before drawing
        btns.clear(); boxes.clear();

        switch(app.tab){
            case 0: drawDash    (window,font,app,btns,mouse); break;
            case 1: drawRegister(window,font,app,btns,boxes,mouse); break;
            case 2: drawDispatch(window,font,app,btns,boxes,mouse); break;
            case 3: drawPatients(window,font); break;
            case 4: drawSearch  (window,font,app,btns,boxes,mouse); break;
        }

        window.display();
    }
}
