// Bipartite graph detection (BFS two-colouring).
// A graph is bipartite if its vertices can be split into two sets with
// every edge going between the sets - equivalently, it can be 2-coloured,
// equivalently it has no odd-length cycle. BFS colours each vertex the
// opposite of the one that discovered it; if an edge ever joins two
// vertices of the same colour, the graph isn't bipartite.
// Runs from every unvisited vertex so disconnected graphs work.
// O(V + E).
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

/** Undirected graph that can test whether it is bipartite. */
class Graph {
    int V;
    vector<vector<int>> adj;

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
     * Two-colours the graph with BFS from every unvisited vertex. Time O(V +
     * E).
     * color[i] is -1 (uncoloured), 0 or 1 afterwards
     *
     * @param color output vertex colours, 0 or 1
     * @return true if the graph is bipartite
     */
    bool isBipartite(vector<int> &color) {
        color.assign(V, -1);

        for (int s = 0; s < V; s++) {
            if (color[s] != -1)
                continue;

            queue<int> q;
            color[s] = 0;
            q.push(s);

            while (!q.empty()) {
                int u = q.front();
                q.pop();
                for (int v : adj[u]) {
                    if (color[v] == -1) {
                        color[v] = 1 - color[u];
                        q.push(v);
                    } else if (color[v] == color[u]) {
                        return false;
                    }
                }
            }
        }
        return true;
    }
};

int main() {
    vector<int> color;

    // 4-cycle 0-1-2-3: even cycle, so bipartite
    Graph square(4);
    square.addEdge(0, 1);
    square.addEdge(1, 2);
    square.addEdge(2, 3);
    square.addEdge(3, 0);
    bool ok = square.isBipartite(color);
    cout << "4-cycle: " << (ok ? "bipartite" : "not bipartite") << "\n";
    if (ok)
        for (int i = 0; i < 4; i++)
            cout << "  vertex " << i << " -> set " << color[i] << "\n";

    // triangle: odd cycle, never bipartite
    Graph triangle(3);
    triangle.addEdge(0, 1);
    triangle.addEdge(1, 2);
    triangle.addEdge(2, 0);
    cout << "Triangle: " << (triangle.isBipartite(color) ? "bipartite" : "not bipartite") << "\n";
    return 0;
}
