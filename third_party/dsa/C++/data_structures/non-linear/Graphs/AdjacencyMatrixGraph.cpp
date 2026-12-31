// Undirected graph as a V x V matrix - matrix[i][j] is 1 if there's an
// edge between i and j. Costs O(V^2) memory no matter how sparse the
// graph is, but in exchange hasEdge is O(1) instead of walking a list,
// which is the whole tradeoff versus AdjacencyListGraph.
#include <iostream>
#include <vector>
using namespace std;

class Graph
{
private:
    int numVertices;
    vector<vector<int>> matrix;

public:
    Graph(int vertices) : numVertices(vertices), matrix(vertices, vector<int>(vertices, 0)) {}

    // symmetric matrix since the graph is undirected
    void addEdge(int src, int dest)
    {
        if (src < 0 || dest < 0 || src >= numVertices || dest >= numVertices) {
            cout << "Vertex out of range\n";
            return;
        }

        matrix[src][dest] = 1;
        matrix[dest][src] = 1;
    }

    void display()
    {
        for (int i = 0; i < numVertices; i++)
        {
            for (int j = 0; j < numVertices; j++)
                cout << matrix[i][j] << " ";
            cout << endl;
        }
    }

    int getNumVertices() const { return numVertices; }

    bool hasEdge(int src, int dest) const { return matrix[src][dest] != 0; }
};
