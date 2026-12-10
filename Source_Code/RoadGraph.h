#pragma once
// Manual adjacency list; non-negative undirected road distances.
class RoadGraph {
public:
    explicit RoadGraph(int vertices);
    ~RoadGraph();
    RoadGraph(const RoadGraph&) = delete;
    RoadGraph& operator=(const RoadGraph&) = delete;
    void addRoad(int from, int to, double distance);
    double shortestDistance(int from, int to) const;
private:
    struct Edge { int to; double weight; Edge* next; };
    Edge** heads_;
    int vertices_;
    void check(int vertex) const;
};
