// Depth-First Search on a graph stored as an adjacency list, done
// iteratively with an explicit stack instead of recursion - avoids
// growing the call stack on graphs deep enough to risk overflow.
// Same O(V + E) as the recursive version, just a different mechanism
// for remembering where to backtrack to.
#include <iostream>
#include <stack>
#include <vector>

#include "../../data_structures/non-linear/Graphs/AdjacencyListGraph.cpp"
using namespace std;

void DFS(Graph &graph, int start) {
    vector<bool> visited(graph.getNumVertices(), false);
    stack<int> s;
    s.push(start);

    while (!s.empty()) {
        int vertex = s.top();
        s.pop();

        // a vertex can be pushed more than once before it's popped, so only
        // act on the first time it comes off the stack
        if (visited[vertex])
            continue;
        visited[vertex] = true;
        cout << vertex << " ";

        for (int neighbor : graph.getAdjList(vertex))
            if (!visited[neighbor])
                s.push(neighbor);
    }
    cout << endl;
}

int main() {
    Graph graph(5);
    graph.addEdge(0, 1);
    graph.addEdge(0, 2);
    graph.addEdge(1, 3);
    graph.addEdge(2, 4);

    DFS(graph, 0);
    return 0;
}
