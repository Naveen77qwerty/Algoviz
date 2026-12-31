// Same idea as AdjacencyListGraph, but each list entry also carries an
// edge weight so this can back weighted-graph algorithms (Dijkstra,
// Prim, etc). Still O(V+E) space, still O(degree) to list a vertex's
// neighbors - just a pair instead of a bare int in each list node.
#include <iostream>
#include <list>
#include <vector>
using namespace std;

class Graph
{
private:
    int numVertices;
    vector<list<pair<int, int>>> adjLists; // {neighbor, weight}

public:
    Graph(int vertices) : numVertices(vertices), adjLists(vertices) {}

    // undirected: weight applies the same going either direction
    void addEdge(int src, int dest, int weight)
    {
        if (src < 0 || dest < 0 || src >= numVertices || dest >= numVertices) {
            cout << "Vertex out of range\n";
            return;
        }

        adjLists[src].push_back({dest, weight});
        adjLists[dest].push_back({src, weight});
    }

    void display()
    {
        for (int i = 0; i < numVertices; i++)
        {
            cout << i << ": ";
            for (auto &[neighbor, weight] : adjLists[i])
                cout << "(" << neighbor << ", " << weight << ") ";
            cout << endl;
        }
    }

    int getNumVertices() const { return numVertices; }

    const list<pair<int, int>> &getAdjList(int vertex) const { return adjLists[vertex]; }
};
