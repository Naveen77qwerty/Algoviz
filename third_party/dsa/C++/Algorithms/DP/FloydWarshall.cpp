// Floyd-Warshall - all-pairs shortest paths in one shot.
// dist[i][j] starts as the direct edge weight, and for every possible
// "middle" vertex k we check if routing i -> k -> j beats the current
// best i -> j. By the time k has looped through every vertex, every
// possible intermediate stop has been considered. O(V^3), but dead
// simple and handles negative edges fine (no negative cycles though).
#include <iostream>
#include <vector>
using namespace std;

const int INF = 99999;

void floydWarshall(vector<vector<int>> graph) {
  int V = graph.size();
  vector<vector<int>> dist = graph;

  // k must be the outermost loop - dist[i][j] after k iterations only
  // considers paths through {0..k} as intermediates, so later k's builds
  // correctly on top of earlier ones
  for (int k = 0; k < V; k++) {
    for (int i = 0; i < V; i++) {
      for (int j = 0; j < V; j++) {
        if (dist[i][k] != INF && dist[k][j] != INF) {
          dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j]);
        }
      }
    }
  }

  for (int i = 0; i < V; i++) {
    for (int j = 0; j < V; j++) {
      if (dist[i][j] == INF) {
        cout << "INF ";
      } else {
        cout << dist[i][j] << " ";
      }
    }
    cout << endl;
  }
}

int main() {
  vector<vector<int>> graph = {
    {0, 5, INF, 10},
    {INF, 0, 3, INF},
    {INF, INF, 0, 1},
    {INF, INF, INF, 0}
  };

  floydWarshall(graph);

  return 0;
}
