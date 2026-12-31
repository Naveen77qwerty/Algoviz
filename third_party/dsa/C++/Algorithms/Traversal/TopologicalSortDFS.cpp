// Topological sort via DFS - run a DFS from every unvisited vertex and, the
// moment a vertex finishes (all its descendants are done), push it onto a
// stack. A vertex only finishes after everything it points to has already
// finished, so popping the stack front to back yields an order where every
// edge u -> v has u appearing before v. Only works on a directed acyclic
// graph (DAG); a cycle would need a vertex to finish before itself. O(V + E).
#include <iostream>
#include <list>
#include <stack>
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

// visits every descendant of vertex first, then pushes vertex - so the stack
// fills in reverse finishing order (last finished ends up on top)
void topologicalSortUtil(Graph &graph, int vertex, vector<bool> &visited, stack<int> &order) {
    visited[vertex] = true;

    for (int neighbor : graph.getAdjList(vertex))
        if (!visited[neighbor])
            topologicalSortUtil(graph, neighbor, visited, order);

    order.push(vertex);
}

void topologicalSort(Graph &graph) {
    int numVertices = graph.getNumVertices();
    vector<bool> visited(numVertices, false);
    stack<int> order;

    for (int v = 0; v < numVertices; v++)
        if (!visited[v])
            topologicalSortUtil(graph, v, visited, order);

    // popping front to back reverses finishing order into a valid ordering
    while (!order.empty()) {
        cout << order.top() << " ";
        order.pop();
    }
    cout << endl;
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
