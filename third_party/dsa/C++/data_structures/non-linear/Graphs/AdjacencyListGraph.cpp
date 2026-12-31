// Undirected graph stored as an adjacency list - one linked list per
// vertex holding its neighbors. Way lighter on memory than an adjacency
// matrix for sparse graphs (O(V+E) vs O(V^2)), and listing a vertex's
// neighbors is O(degree) instead of scanning a whole row.
#include <iostream>
#include <list>
#include <vector>
using namespace std;

class Graph
{
private:
    int numVertices;
    vector<list<int>> adjLists;

public:
    Graph(int vertices) : numVertices(vertices), adjLists(vertices) {}

    // undirected, so the edge goes in both lists
    void addEdge(int src, int dest)
    {
        if (src < 0 || dest < 0 || src >= numVertices || dest >= numVertices) {
            cout << "Vertex out of range\n";
            return;
        }

        adjLists[src].push_back(dest);
        adjLists[dest].push_back(src);
    }

    void display()
    {
        for (int i = 0; i < numVertices; i++)
        {
            cout << i << ": ";
            for (int neighbor : adjLists[i])
                cout << neighbor << " ";
            cout << endl;
        }
    }

    int getNumVertices() const { return numVertices; }

    const list<int> &getAdjList(int vertex) const { return adjLists[vertex]; }
};
