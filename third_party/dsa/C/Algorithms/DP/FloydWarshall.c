// Floyd-Warshall - all-pairs shortest paths in O(V^3).
// Core idea: for every pair (i, j), ask "does going through vertex k
// give a shorter path than what we already know?" and do that for
// every k in order. By the time k has looped through all vertices,
// dist[i][j] accounts for every possible intermediate stop.
#include <stdio.h>

#define V 4
#define INF 99999

int min(int a, int b) {
  return a < b ? a : b;
}

void floydWarshall(int graph[][V]) {
  int dist[V][V];

  // start from the direct edges (or INF if there isn't one)
  for (int i = 0; i < V; i++) {
    for (int j = 0; j < V; j++) {
      dist[i][j] = graph[i][j];
    }
  }

  // k must be the outermost loop - dist[i][k] and dist[k][j] need to
  // already reflect paths through vertices 0..k-1 before we use them
  for (int k = 0; k < V; k++) {
    for (int i = 0; i < V; i++) {
      for (int j = 0; j < V; j++) {
        // guard against INF + INF wrapping into a bogus "shorter" path
        if (dist[i][k] != INF && dist[k][j] != INF) {
          dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j]);
        }
      }
    }
  }

  for (int i = 0; i < V; i++) {
    for (int j = 0; j < V; j++) {
      if (dist[i][j] == INF) {
        printf("INF ");
      } else {
        printf("%d ", dist[i][j]);
      }
    }
    printf("\n");
  }
}

int main() {
  int graph[V][V] = {
    {0, 5, INF, 10},
    {INF, 0, 3, INF},
    {INF, INF, 0, 1},
    {INF, INF, INF, 0}
  };

  floydWarshall(graph);

  return 0;
}
