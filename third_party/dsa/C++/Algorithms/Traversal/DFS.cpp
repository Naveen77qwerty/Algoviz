// Depth-First Search on a graph stored as an adjacency list.
// Goes as deep as possible down one path before backtracking, using
// the call stack instead of an explicit stack structure. Same O(V + E)
// as BFS, just a different order of visiting things.
#include <iostream>
#include <vector>

#include "../../data_structures/non-linear/Graphs/AdjacencyListGraph.cpp"
using namespace std;

// visited is shared across the whole recursion so we never revisit a
// vertex or loop forever on a cycle
void DFSUtil(Graph &graph, int vertex, vector<bool> &visited) {
    visited[vertex] = true;
    cout << vertex << " ";

    for (int neighbor : graph.getAdjList(vertex))
        if (!visited[neighbor])
            DFSUtil(graph, neighbor, visited);
}

void DFS(Graph &graph, int start) {
    vector<bool> visited(graph.getNumVertices(), false);
    DFSUtil(graph, start, visited);
    cout << endl;
}
