// Boruvka's algorithm for Minimum Spanning Tree.
// Different flavor of greedy than Kruskal/Prim: every component picks
// its own cheapest outgoing edge *simultaneously* each round, and all
// of those are safe to add (cut property again, just applied to many
// cuts at once). Since every component merges with at least one other
// per round, the number of components at least halves each pass, so
// this finishes in O(log V) rounds, O(E log V) overall.
#include <algorithm>
#include <iostream>
#include <vector>

#include "../../data_structures/non-linear/Graphs/WeightedGraph.cpp"
using namespace std;

// no path compression here, fine since these graphs are tiny
int find(vector<int> &parent, int i) {
    while (parent[i] != i)
        i = parent[i];
    return i;
}

// union by rank so the disjoint-set trees don't degenerate into chains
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

void boruvka(Graph &graph) {
    int numVertices = graph.getNumVertices();
    const vector<Edge> &edges = graph.getEdges();

    vector<int> parent(numVertices), rank(numVertices, 0);
    for (int i = 0; i < numVertices; i++)
        parent[i] = i;

    int numComponents = numVertices;
    int totalWeight = 0;

    // stop once everything's merged into a single tree
    while (numComponents > 1) {
        // cheapest[c] = index of the cheapest edge leaving component c, found so far this round
        vector<int> cheapest(numVertices, -1);

        // scan every edge once and let each endpoint's component record it
        // if it beats whatever that component already has
        for (size_t i = 0; i < edges.size(); i++) {
            const Edge &e = edges[i];
            int set1 = find(parent, e.src);
            int set2 = find(parent, e.dest);

            if (set1 == set2)
                continue;

            if (cheapest[set1] == -1 || edges[cheapest[set1]].weight > e.weight)
                cheapest[set1] = i;
            if (cheapest[set2] == -1 || edges[cheapest[set2]].weight > e.weight)
                cheapest[set2] = i;
        }

        // no tree has an edge out: the graph is in pieces, and no more rounds
        // can join them (without this, a disconnected graph looped forever)
        if (count(cheapest.begin(), cheapest.end(), -1) == numVertices)
            break;

        // now actually merge using each component's chosen cheapest edge
        for (int i = 0; i < numVertices; i++) {
            if (cheapest[i] == -1)
                continue;

            const Edge &e = edges[cheapest[i]];
            int set1 = find(parent, e.src);
            int set2 = find(parent, e.dest);

            // could already be merged if the edge was picked by both endpoints
            if (set1 != set2) {
                cout << e.src << " - " << e.dest << " : " << e.weight << endl;
                totalWeight += e.weight;
                unionSets(parent, rank, set1, set2);
                numComponents--;
            }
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

    boruvka(graph);
    return 0;
}
