#include "RoadGraph.h"
#include <cmath>
#include <limits>
#include <stdexcept>
RoadGraph::RoadGraph(int n) : heads_(nullptr), vertices_(n) {
    if(n<=0) throw std::invalid_argument("Graph must have vertices");
    heads_=new Edge*[n]();
}
RoadGraph::~RoadGraph() {
    for(int i=0;i<vertices_;++i) { auto e=heads_[i]; while(e) { auto next=e->next; delete e; e=next; } }
    delete[] heads_;
}
void RoadGraph::check(int v) const { if(v<0 || v>=vertices_) throw std::out_of_range("Invalid road vertex"); }
void RoadGraph::addRoad(int a,int b,double w) {
    check(a); check(b);
    if(w<0 || !std::isfinite(w)) throw std::invalid_argument("Road weight must be finite and non-negative");
    if(a==b) { heads_[a]=new Edge{b,w,heads_[a]}; return; }
    auto first=new Edge{b,w,heads_[a]};
    Edge* second=nullptr;
    try { second=new Edge{a,w,heads_[b]}; } catch(...) { delete first; throw; }
    heads_[a]=first; heads_[b]=second;
}
double RoadGraph::shortestDistance(int from,int to) const {
    check(from); check(to);
    auto dist=new double[vertices_];
    bool* used=nullptr;
    try { used=new bool[vertices_](); } catch(...) { delete[] dist; throw; }
    const double infinity=std::numeric_limits<double>::infinity();
    for(int i=0;i<vertices_;++i) dist[i]=infinity;
    dist[from]=0;
    for(int step=0;step<vertices_;++step) {
        int u=-1;
        for(int v=0;v<vertices_;++v) if(!used[v] && (u<0 || dist[v]<dist[u])) u=v;
        if(u<0 || !std::isfinite(dist[u])) break;
        used[u]=true;
        for(auto e=heads_[u];e;e=e->next) if(dist[u]+e->weight<dist[e->to]) dist[e->to]=dist[u]+e->weight;
    }
    double result=dist[to]; delete[] used; delete[] dist; return result;
}
