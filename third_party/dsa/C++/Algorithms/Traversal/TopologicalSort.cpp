// Topological sort via Kahn's algorithm - repeatedly peel off vertices that
// have no remaining incoming edges (in-degree 0), since a vertex with
// nothing left pointing into it can safely go next in the ordering. Removing
// a vertex drops the in-degree of everything it points to, which can free up
// new vertices to peel off next - a BFS-style frontier driven by a queue
// instead of a stack. Only works on a directed acyclic graph (DAG): if fewer
// than numVertices vertices ever get peeled off, a cycle is blocking the
// rest and no valid ordering exists. O(V + E), same as BFS/DFS.
#include <iostream>
#include <list>
#include <queue>
#include <vector>
using namespace std;

class Graph {
private:
    int numVertices;
    vector<list<int>> adjLists;

public:
    Graph(int vertices) : numVertices(vertices), adjLists(vertices) {}

    // directed: unlike an undirected graph, the edge only goes in src's list
    void addEdge(int src, int dest) {
        if (src < 0 || dest < 0 || src >= numVertices || dest >= numVertices) {
            cout << "Vertex out of range\n";
            return;
        }
         adjLists[src].push_back(dest); }

    int getNumVertices() const { return numVertices; }

    const list<int> &getAdjList(int vertex) const { return adjLists[vertex]; }
};

void topologicalSort(Graph &graph) {
    int numVertices = graph.getNumVertices();
    vector<int> inDegree(numVertices, 0);

    // an edge u -> v means v gains one incoming edge
    for (int u = 0; u < numVertices; u++)
        for (int v : graph.getAdjList(u))
            inDegree[v]++;

    queue<int> q;
    for (int v = 0; v < numVertices; v++)
        if (inDegree[v] == 0)
            q.push(v);

    int visitedCount = 0;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        cout << u << " ";
        visitedCount++;

        // removing u frees up any neighbor whose last incoming edge was from u
        for (int v : graph.getAdjList(u))
            if (--inDegree[v] == 0)
                q.push(v);
    }
    cout << endl;

    // fewer vertices output than exist means some are stuck in a cycle and
    // never reached in-degree 0
    if (visitedCount != numVertices)
        cout << "Graph has a cycle, no valid topological ordering exists" << endl;
}

int main() {
    Graph graph(6);
    graph.addEdge(5, 2);
    graph.addEdge(5, 0);
    graph.addEdge(4, 0);
    graph.addEdge(4, 1);
    graph.addEdge(2, 3);
    graph.addEdge(3, 1);

    topologicalSort(graph);
    return 0;
}
