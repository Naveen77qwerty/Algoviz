// Kruskal's algorithm for Minimum Spanning Tree.
// Sort all edges cheapest first, then walk down the list adding an
// edge whenever it connects two components that aren't already joined
// (checked via union-find). Adding the globally cheapest edge that
// doesn't create a cycle is always safe - that's the cut property.
// O(E log E) for the sort, near-O(E) for the union-find part.
#include <algorithm>
#include <iostream>
#include <vector>

#include "../../data_structures/non-linear/Graphs/WeightedGraph.cpp"
using namespace std;

// find with no path compression - okay for the small demo graphs here
int find(vector<int> &parent, int i) {
    while (parent[i] != i)
        i = parent[i];
    return i;
}

// union by rank keeps the disjoint-set trees flat-ish
void unionSets(vector<int> &parent, vector<int> &rank, int x, int y) {
    if (rank[x] < rank[y]) {
        parent[x] = y;
    } else if (rank[x] > rank[y]) {
        parent[y] = x;
    } else {
        parent[y] = x;
        rank[x]++;
    }
}

void kruskal(Graph &graph) {
    int numVertices = graph.getNumVertices();
    // work on a copy so sorting doesn't disturb the graph's own edge list
    vector<Edge> sortedEdges = graph.getEdges();
    sort(sortedEdges.begin(), sortedEdges.end(),
         [](const Edge &a, const Edge &b) { return a.weight < b.weight; });

    vector<int> parent(numVertices), rank(numVertices, 0);
    for (int i = 0; i < numVertices; i++)
        parent[i] = i;

    int totalWeight = 0;
    int edgeCount = 0;

    // a spanning tree on V vertices always has exactly V-1 edges, so we
    // can stop early the moment we hit that count
    for (size_t i = 0; i < sortedEdges.size() && edgeCount < numVertices - 1; i++) {
        Edge &e = sortedEdges[i];
        int rootSrc = find(parent, e.src);
        int rootDest = find(parent, e.dest);

        // same root means src and dest are already connected - adding
        // this edge would just create a cycle, so skip it
        if (rootSrc != rootDest) {
            cout << e.src << " - " << e.dest << " : " << e.weight << endl;
            totalWeight += e.weight;
            unionSets(parent, rank, rootSrc, rootDest);
            edgeCount++;
        }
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

    kruskal(graph);
    return 0;
}
