// Dijkstra's shortest path from a single source.
// Greedy idea: the closest unvisited vertex already has its final
// shortest distance locked in, because every other unvisited vertex
// is at least as far and edges only add non-negative weight - there's
// no way a longer detour beats it. This version scans linearly for
// the minimum each round instead of using a heap, so it's O(V^2)
// rather than the O(E log V) you'd get with a proper priority queue.
#include <climits>
#include <iostream>
#include <vector>

#include "../../data_structures/non-linear/Graphs/WeightedAdjacencyListGraph.cpp"
using namespace std;

// stands in for extract-min on a priority queue - simple but O(V) per call
int minDistance(vector<int> &dist, vector<bool> &visited, int numVertices) {
    int min = INT_MAX, minIndex = -1;
    for (int v = 0; v < numVertices; v++) {
        if (!visited[v] && dist[v] <= min) {
            min = dist[v];
            minIndex = v;
        }
    }
    return minIndex;
}

void printSolution(vector<int> &dist) {
    cout << "Vertex \t Distance from source" << endl;
    for (size_t i = 0; i < dist.size(); i++)
        cout << i << " \t " << dist[i] << endl;
}

void dijkstra(Graph &graph, int src) {
    int numVertices = graph.getNumVertices();
    vector<int> dist(numVertices, INT_MAX);
    vector<bool> visited(numVertices, false);

    dist[src] = 0;

    // one vertex finalized per round covers everything reachable from src
    for (int count = 0; count < numVertices - 1; count++) {
        int u = minDistance(dist, visited, numVertices);
        if (u == -1)
            break;  // nothing left is reachable
        visited[u] = true;

        // relax u's neighbors - see if routing through u shortens their distance
        for (auto &[v, weight] : graph.getAdjList(u))
            if (!visited[v] && dist[u] != INT_MAX && dist[u] + weight < dist[v])
                dist[v] = dist[u] + weight;
    }

    printSolution(dist);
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

    dijkstra(graph, 0);
    return 0;
}
