// Weighted version of EdgeListGraph - same flat-list representation,
// just with a weight tacked onto each edge. Good fit for algorithms
// that want to process edges sorted by weight (Kruskal's MST is the
// classic case) since there's no per-vertex structure to rebuild.
#include <iostream>
#include <vector>
using namespace std;

class Edge
{
public:
    int src, dest, weight;

    Edge(int s, int d, int w) : src(s), dest(d), weight(w) {}
};

class Graph
{
private:
    int numVertices;
    vector<Edge> edges;

public:
    Graph(int vertices) : numVertices(vertices) {}

    void addEdge(int src, int dest, int weight) {
        if (src < 0 || dest < 0 || src >= numVertices || dest >= numVertices) {
            cout << "Vertex out of range\n";
            return;
        }
         edges.push_back(Edge(src, dest, weight)); }

    void display()
    {
        for (Edge &e : edges)
            cout << e.src << " - " << e.dest << " : " << e.weight << endl;
    }

    int getNumVertices() const { return numVertices; }

    const vector<Edge> &getEdges() const { return edges; }
};
