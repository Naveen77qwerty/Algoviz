// Bellman-Ford shortest paths from a single source.
// Unlike Dijkstra this handles negative edge weights, because instead
// of greedily locking in the closest vertex it just relaxes every edge
// V-1 times - that's enough passes to guarantee the shortest path
// (which has at most V-1 edges) has been fully propagated. O(V*E).
#include <iostream>
#include <vector>
#include <climits>
using namespace std;

struct Edge {
  int src, dest, weight;
};

void bellmanFord(vector<Edge> &edges, int V, int source) {
  vector<int> dist(V, INT_MAX);
  dist[source] = 0;

  // V-1 rounds of relaxing every edge - any more passes than that
  // can't improve a valid shortest path, only a negative cycle would
  for (int i = 1; i <= V - 1; i++) {
    for (Edge &e : edges) {
      if (dist[e.src] != INT_MAX && dist[e.src] + e.weight < dist[e.dest]) {
        dist[e.dest] = dist[e.src] + e.weight;
      }
    }
  }

  // one extra pass: if anything can still improve, there's a negative
  // cycle and "shortest path" doesn't even make sense anymore
  for (Edge &e : edges) {
    if (dist[e.src] != INT_MAX && dist[e.src] + e.weight < dist[e.dest]) {
      cout << "Graph contains a negative weight cycle" << endl;
      return;
    }
  }

  for (int i = 0; i < V; i++) {
    cout << "Vertex " << i << ": " << dist[i] << endl;
  }
}

int main() {
  int V = 5;
  vector<Edge> edges = {
    {0, 1, -1}, {0, 2, 4},
    {1, 2, 3}, {1, 3, 2}, {1, 4, 2},
    {3, 2, 5}, {3, 1, 1},
    {4, 3, -3}
  };

  bellmanFord(edges, V, 0);

  return 0;
}
