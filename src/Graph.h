#pragma once
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Graph {
public:
    enum class EdgeStatus { Open, Closed, DoesNotExist };

    struct EdgeData {
        int time;
        bool closed;
    };

    void addEdge(int u, int v, int time);
    bool toggleClosure(int u, int v);
    EdgeStatus edgeStatus(int u, int v) const;
    bool isConnected(int a, int b) const;
    std::unordered_map<int,int> dijkstra(int start) const;
    std::unordered_map<int,int> dijkstraWithParent(int start, std::unordered_map<int,int>& parent) const;
    int mstCost(const std::unordered_set<int>& vertices) const;

private:
    std::vector<EdgeData> edges_;
    std::unordered_map<int, std::vector<std::pair<int,int> > > adj_;

    int findEdge(int u, int v) const;
};
