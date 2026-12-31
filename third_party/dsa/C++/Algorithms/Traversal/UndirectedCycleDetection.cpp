// Cycle detection in an undirected graph, via both DFS and BFS.
// In an undirected graph every edge is seen from both ends, so simply
// meeting a visited neighbour is not a cycle - it is usually just the edge
// we came along. Track each vertex's parent: a visited neighbour that is
// NOT the parent means a second route to it, i.e. a cycle.
// Both versions are O(V + E); they loop over all vertices to cover
// disconnected graphs.
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

/** Undirected graph with DFS and BFS cycle detection. */
class Graph {
    int V;
    vector<vector<int>> adj;

    /**
     * DFS that reports a cycle when it meets a visited vertex other than its
     * parent.
     *
     * @param u vertex to explore
     * @param parent vertex we arrived from (-1 for the start)
     * @param visited visited flags
     * @return true if a cycle was found
     */
    bool dfsCycle(int u, int parent, vector<bool> &visited) {
        visited[u] = true;
        for (int v : adj[u]) {
            if (!visited[v]) {
                if (dfsCycle(v, u, visited))
                    return true;
            } else if (v != parent) {
                return true;
            }
        }
        return false;
    }

    /**
     * BFS from start that reports a cycle when it meets a visited vertex
     * other than the current vertex's parent.
     *
     * @param start vertex to begin from
     * @param visited visited flags
     * @return true if a cycle was found in this component
     */
    bool bfsCycle(int start, vector<bool> &visited) {
        vector<int> parent(V, -1);
        queue<int> q;
        visited[start] = true;
        q.push(start);

        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : adj[u]) {
                if (!visited[v]) {
                    visited[v] = true;
                    parent[v] = u;
                    q.push(v);
                } else if (v != parent[u]) {
                    return true;
                }
            }
        }
        return false;
    }

public:
    Graph(int V) : V(V), adj(V) {}

    /**
     * Adds an undirected edge between u and v.
     *
     * @param u one endpoint
     * @param v the other endpoint
     */
    void addEdge(int u, int v) {
        if (u < 0 || v < 0 || u >= V || v >= V) {
            cout << "Vertex out of range\n";
            return;
        }

        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    /**
     * Cycle check using DFS over every component. Time O(V + E).
     *
     * @return true if the graph contains a cycle
     */
    bool hasCycleDFS() {
        vector<bool> visited(V, false);
        for (int i = 0; i < V; i++)
            if (!visited[i] && dfsCycle(i, -1, visited))
                return true;
        return false;
    }

    /**
     * Cycle check using BFS over every component. Time O(V + E).
     *
     * @return true if the graph contains a cycle
     */
    bool hasCycleBFS() {
        vector<bool> visited(V, false);
        for (int i = 0; i < V; i++)
            if (!visited[i] && bfsCycle(i, visited))
                return true;
        return false;
    }
};

int main() {
    // a path 0-1-2-3 and a separate edge 4-5: a forest, no cycle
    Graph g(6);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(4, 5);
    cout << "Forest  - DFS: " << (g.hasCycleDFS() ? "cycle" : "no cycle")
         << ", BFS: " << (g.hasCycleBFS() ? "cycle" : "no cycle") << "\n";

    // closing 3-0 makes the cycle 0-1-2-3
    g.addEdge(3, 0);
    cout << "Cycle   - DFS: " << (g.hasCycleDFS() ? "cycle" : "no cycle")
         << ", BFS: " << (g.hasCycleBFS() ? "cycle" : "no cycle") << "\n";
    return 0;
}
