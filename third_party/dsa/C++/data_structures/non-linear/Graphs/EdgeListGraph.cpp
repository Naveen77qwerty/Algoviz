// Graph stored as just a flat list of edges rather than per-vertex
// neighbor lists. Cheapest representation to build and to iterate "all
// edges" over (handy for algorithms like Kruskal's that just want to
// sort every edge by weight), but checking "are u and v connected" means
// scanning the whole list since there's no per-vertex index.
#include <iostream>
#include <vector>
using namespace std;

class Edge
{
public:
    int src, dest;

    Edge(int s, int d) : src(s), dest(d) {}
};

class Graph
{
private:
    int numVertices;
    vector<Edge> edges;

public:
    Graph(int vertices) : numVertices(vertices) {}

    void addEdge(int src, int dest) {
        if (src < 0 || dest < 0 || src >= numVertices || dest >= numVertices) {
            cout << "Vertex out of range\n";
            return;
        }
         edges.push_back(Edge(src, dest)); }

    void display()
    {
        for (Edge &e : edges)
            cout << e.src << " - " << e.dest << endl;
    }

    int getNumVertices() const { return numVertices; }

    const vector<Edge> &getEdges() const { return edges; }
};
