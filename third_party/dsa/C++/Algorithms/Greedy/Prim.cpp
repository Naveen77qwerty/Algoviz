// Prim's algorithm for Minimum Spanning Tree.
// Unlike Kruskal (which grows a forest), Prim grows a single tree from
// one starting vertex, at each step adding the cheapest edge that has
// exactly one endpoint already in the tree. That's the cut property
// again, applied to the cut between "in the tree" and "not yet". This
// is the naive O(V*E) version that rescans all edges every round -
// a heap-based adjacency list version would do better.
#include <climits>
#include <iostream>
#include <vector>

#include "../../data_structures/non-linear/Graphs/WeightedGraph.cpp"
using namespace std;

void prim(Graph &graph) {
    int numVertices = graph.getNumVertices();
    vector<bool> visited(numVertices, false);
    visited[0] = true;  // arbitrary starting vertex

    int totalWeight = 0;
    int edgeCount = 0;

    // tree has V-1 edges once complete
    while (edgeCount < numVertices - 1) {
        int minWeight = INT_MAX;
        int minSrc = -1, minDest = -1;

        // an edge "crosses the cut" when exactly one endpoint is visited -
        // that's the only kind of edge that can safely grow the tree
        for (const Edge &e : graph.getEdges()) {
            if (visited[e.src] != visited[e.dest] && e.weight < minWeight) {
                minWeight = e.weight;
                minSrc = visited[e.src] ? e.src : e.dest;
                minDest = visited[e.src] ? e.dest : e.src;
            }
        }

        if (minSrc == -1)
            break;  // graph isn't connected, nothing left to add

        cout << minSrc << " - " << minDest << " : " << minWeight << endl;
        visited[minDest] = true;
        totalWeight += minWeight;
        edgeCount++;
    }

    cout << "Total weight: " << totalWeight << endl;
}

int main() {
    Graph graph(5);
    graph.addEdge(0, 1, 2);
    graph.addEdge(0, 3, 6);
    graph.addEdge(1, 2, 3);
    graph.addEdge(1, 3, 8);
    graph.addEdge(1, 4, 5);
    graph.addEdge(2, 4, 7);
    graph.addEdge(3, 4, 9);

    prim(graph);
    return 0;
}
