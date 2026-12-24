// Breadth-First Search on a graph stored as an adjacency list.
// Explores level by level using a FIFO queue, which is what guarantees
// we find the shortest path (in edge count) from start to everywhere
// reachable. O(V + E) since every vertex and edge is touched once.
// The STL queue here replaces the hand-rolled linked-list queue from
// the C version - same idea, less bookkeeping.
#include <iostream>
#include <queue>
#include <vector>

#include "../../data_structures/non-linear/Graphs/AdjacencyListGraph.cpp"
using namespace std;

void BFS(Graph &graph, int start) {
    vector<bool> visited(graph.getNumVertices(), false);
    queue<int> q;

    // mark visited the moment something's pushed, not when it's popped -
    // otherwise the same vertex could get queued multiple times before
    // it's processed
    visited[start] = true;
    q.push(start);

    while (!q.empty()) {
        int curr = q.front();
        q.pop();
        cout << curr << " ";

        for (int neighbor : graph.getAdjList(curr)) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                q.push(neighbor);
            }
        }
    }
    cout << endl;
}

int main() {
    Graph graph(6);
    graph.addEdge(0, 1);
    graph.addEdge(0, 2);
    graph.addEdge(1, 3);
    graph.addEdge(2, 3);
    graph.addEdge(3, 4);
    graph.addEdge(4, 5);

    cout << "BFS from 0: ";
    BFS(graph, 0);
    return 0;
}
