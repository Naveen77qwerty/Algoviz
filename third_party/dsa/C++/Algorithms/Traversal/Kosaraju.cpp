// Kosaraju's algorithm for Strongly Connected Components (SCCs).
// 1. DFS the graph, pushing each vertex on a stack when it finishes.
// 2. Reverse every edge. SCCs stay the same but the edges between
//    different SCCs now point the other way.
// 3. Pop vertices off the stack; each DFS on the reversed graph from an
//    unvisited vertex reaches exactly that vertex's SCC and nothing else.
// O(V + E), two DFS passes.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

/** Directed graph with Kosaraju's strongly-connected-components search. */
class Graph {
    int V;
    vector<vector<int>> adj, radj;  // radj = reversed graph

    /**
     * First pass: DFS that records vertices in order of finishing time.
     *
     * @param u vertex to explore
     * @param visited visited flags
     * @param order receives vertices by finish time
     */
    void fillOrder(int u, vector<bool> &visited, vector<int> &order) {
        visited[u] = true;
        for (int v : adj[u])
            if (!visited[v])
                fillOrder(v, visited, order);
        order.push_back(u);  // finished: everything reachable is done
    }

    /**
     * Second pass: DFS over the reversed graph, printing the vertices of one
     * SCC.
     *
     * @param u vertex to explore
     * @param visited visited flags
     */
    void collect(int u, vector<bool> &visited) {
        visited[u] = true;
        cout << " " << u;
        for (int v : radj[u])
            if (!visited[v])
                collect(v, visited);
    }

public:
    Graph(int V) : V(V), adj(V), radj(V) {}

    /**
     * Adds a directed edge from u to v.
     *
     * @param u source vertex
     * @param v destination vertex
     */
    void addEdge(int u, int v) {
        if (u < 0 || v < 0 || u >= V || v >= V) {
            cout << "Vertex out of range\n";
            return;
        }

        adj[u].push_back(v);
        radj[v].push_back(u);
    }

    /**
     * Runs both Kosaraju passes and prints every strongly connected
     * component. Time O(V + E).
     */
    void findSCCs() {
        vector<bool> visited(V, false);
        vector<int> order;
        for (int i = 0; i < V; i++)
            if (!visited[i])
                fillOrder(i, visited, order);

        fill(visited.begin(), visited.end(), false);

        int sccCount = 0;
        for (int i = V - 1; i >= 0; i--) {
            int u = order[i];  // latest finisher first
            if (!visited[u]) {
                cout << "SCC " << ++sccCount << ":";
                collect(u, visited);
                cout << "\n";
            }
        }
    }
};

int main() {
    Graph g(8);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(2, 3);
    g.addEdge(3, 4);
    g.addEdge(4, 5);
    g.addEdge(5, 3);
    g.addEdge(6, 5);
    g.addEdge(6, 7);
    g.addEdge(7, 6);

    g.findSCCs();
    return 0;
}
