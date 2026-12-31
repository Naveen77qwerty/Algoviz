// Cycle detection in a directed graph (DFS, three colours).
// WHITE = not seen, GRAY = on the current DFS path, BLACK = fully done.
// Reaching a GRAY vertex means we found a path back to something we are
// still in the middle of exploring - that's a cycle. Reaching a BLACK
// vertex is harmless (it was fully explored and led nowhere back to us).
// A plain "visited" flag isn't enough: in a directed graph two paths can
// legitimately reach the same vertex (a diamond) without any cycle.
// O(V + E).
#include <iostream>
#include <vector>
using namespace std;

enum Color { WHITE, GRAY, BLACK };

/** Directed graph that can report whether it contains a cycle. */
class Graph {
    int V;
    vector<vector<int>> adj;

    /**
     * DFS from u using white/gray/black colouring; a gray neighbour means a
     * cycle.
     *
     * @param u vertex to explore
     * @param color current colour of every vertex
     * @return true if a cycle is reachable from u
     */
    bool hasCycleFrom(int u, vector<Color> &color) {
        color[u] = GRAY;
        for (int v : adj[u]) {
            if (color[v] == GRAY)
                return true;
            if (color[v] == WHITE && hasCycleFrom(v, color))
                return true;
        }
        color[u] = BLACK;
        return false;
    }

public:
    Graph(int V) : V(V), adj(V) {}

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
     * Checks every vertex so that disconnected graphs are covered. Time O(V +
     * E).
     *
     * @return true if the graph contains a directed cycle
     */
    bool hasCycle() {
        vector<Color> color(V, WHITE);
        for (int i = 0; i < V; i++)
            if (color[i] == WHITE && hasCycleFrom(i, color))
                return true;
        return false;
    }
};

int main() {
    // diamond 0->1->3, 0->2->3 plus a tail: no cycle
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(0, 2);
    g.addEdge(1, 3);
    g.addEdge(2, 3);
    g.addEdge(3, 4);
    cout << "Graph 1: " << (g.hasCycle() ? "cycle detected" : "no cycle") << "\n";

    // add 4 -> 1 and we get 1 -> 3 -> 4 -> 1
    g.addEdge(4, 1);
    cout << "Graph 2: " << (g.hasCycle() ? "cycle detected" : "no cycle") << "\n";
    return 0;
}
