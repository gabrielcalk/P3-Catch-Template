#include "Graph.h"
#include <queue>

using namespace std;

void Graph::addEdge(int u, int v, int time) {
    int idx = (int)edges_.size();
    edges_.push_back({time, false});
    adj_[u].push_back({idx, v});
    adj_[v].push_back({idx, u});
}

bool Graph::toggleClosure(int u, int v) {
    int idx = findEdge(u, v);
    if (idx == -1) return false;
    edges_[idx].closed = !edges_[idx].closed;
    return true;
}

Graph::EdgeStatus Graph::edgeStatus(int u, int v) const {
    int idx = findEdge(u, v);
    if (idx == -1) return EdgeStatus::DoesNotExist;
    return edges_[idx].closed ? EdgeStatus::Closed : EdgeStatus::Open;
}

bool Graph::isConnected(int a, int b) const {
    if (a == b) return true;
    if (!adj_.count(a)) return false;

    unordered_set<int> visited;
    queue<int> q;
    q.push(a);
    visited.insert(a);

    while (!q.empty()) {
        int node = q.front(); q.pop();
        auto it = adj_.find(node);
        if (it == adj_.end()) continue;
        for (auto& p : it->second) {
            int idx = p.first, neighbor = p.second;
            if (!edges_[idx].closed && !visited.count(neighbor)) {
                if (neighbor == b) return true;
                visited.insert(neighbor);
                q.push(neighbor);
            }
        }
    }
    return false;
}

unordered_map<int,int> Graph::dijkstra(int start) const {
    unordered_map<int,int> parent;
    return dijkstraWithParent(start, parent);
}

unordered_map<int,int> Graph::dijkstraWithParent(int start, unordered_map<int,int>& parent) const {
    unordered_map<int,int> dist;
    priority_queue<pair<int,int>, vector<pair<int,int> >, greater<pair<int,int> > > pq;
    dist[start] = 0;
    parent[start] = -1;
    pq.push({0, start});

    while (!pq.empty()) {
        int d = pq.top().first, u = pq.top().second;
        pq.pop();
        if (dist.count(u) && d > dist[u]) continue;
        auto it = adj_.find(u);
        if (it == adj_.end()) continue;
        for (auto& p : it->second) {
            int idx = p.first, v = p.second;
            if (edges_[idx].closed) continue;
            int nd = dist[u] + edges_[idx].time;
            if (!dist.count(v) || nd < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                pq.push({nd, v});
            }
        }
    }
    return dist;
}

int Graph::mstCost(const unordered_set<int>& vertices) const {
    if (vertices.size() <= 1) return 0;

    int start = *vertices.begin();
    unordered_set<int> inMST;
    priority_queue<pair<int,int>, vector<pair<int,int> >, greater<pair<int,int> > > pq;
    int total = 0;

    pq.push({0, start});

    while (!pq.empty() && inMST.size() < vertices.size()) {
        int cost = pq.top().first, u = pq.top().second;
        pq.pop();
        if (inMST.count(u)) continue;
        inMST.insert(u);
        total += cost;

        auto it = adj_.find(u);
        if (it == adj_.end()) continue;
        for (auto& p : it->second) {
            int idx = p.first, v = p.second;
            if (!edges_[idx].closed && vertices.count(v) && !inMST.count(v))
                pq.push({edges_[idx].time, v});
        }
    }
    return total;
}

int Graph::findEdge(int u, int v) const {
    auto it = adj_.find(u);
    if (it == adj_.end()) return -1;
    for (auto& p : it->second) {
        if (p.second == v) return p.first;
    }
    return -1;
}
