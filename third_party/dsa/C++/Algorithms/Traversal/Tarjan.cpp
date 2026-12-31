// Tarjan's algorithm for Strongly Connected Components (SCCs).
// One DFS pass. Every vertex gets a discovery time and a "low-link": the
// earliest discovered vertex reachable from its DFS subtree through the
// stack. When a vertex's low-link equals its own discovery time it is the
// root of an SCC, so everything above it on the stack belongs to that SCC.
// O(V + E) with a single DFS (Kosaraju needs two).
#include <algorithm>
#include <iostream>
#include <stack>
#include <vector>
using namespace std;

/** Directed graph with Tarjan's strongly-connected-components search. */
class Graph {
    int V;
    vector<vector<int>> adj;
    vector<int> disc, low;
    vector<bool> onStack;
    stack<int> st;
    int timer = 0, sccCount = 0;

    /**
     * DFS that assigns discovery/low-link values and pops a full SCC whenever
     * low-link equals discovery time.
     *
     * @param u vertex to explore
     */
    void dfs(int u) {
        disc[u] = low[u] = ++timer;  // 0 means "unvisited", so start times at 1
        st.push(u);
        onStack[u] = true;

        for (int v : adj[u]) {
            if (!disc[v]) {
                dfs(v);
                low[u] = min(low[u], low[v]);
            } else if (onStack[v]) {
                // back edge into the current SCC candidate
                low[u] = min(low[u], disc[v]);
            }
            // an edge to a finished vertex not on the stack points into an
            // already-emitted SCC, so it can't lower low[u]
        }

        if (low[u] == disc[u]) {
            cout << "SCC " << ++sccCount << ":";
            int w;
            do {
                w = st.top();
                st.pop();
                onStack[w] = false;
                cout << " " << w;
            } while (w != u);
            cout << "\n";
        }
    }

public:
    Graph(int V) : V(V), adj(V), disc(V, 0), low(V, 0), onStack(V, false) {}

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
         adj[u].push_back(v); }

    /**
     * Starts a DFS from every unvisited vertex and prints every strongly
     * connected component. Time O(V + E).
     */
    void findSCCs() {
        for (int i = 0; i < V; i++)
            if (!disc[i])
                dfs(i);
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
