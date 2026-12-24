// Dijkstra's shortest path from a single source.
// Greedy idea: once a vertex has the smallest tentative distance among
// all unvisited ones, that distance is already final - nothing left
// unvisited can offer a shorter route to it since all edge weights are
// non-negative. This is the array-scan version, so picking the next
// vertex is O(V) each round -> O(V^2) total instead of the O(E log V)
// you'd get with a real priority queue.
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

#include "../../data_structures/non-linear/Graphs/WeightedAdjacencyListGraph.c"

// linear scan for the closest unvisited vertex - stand-in for a
// min-heap extract-min, just simpler to read for a learning repo
int minDistance(int dist[], bool visited[], int numVertices) {
  int min = INT_MAX, minIndex = -1;
  for (int v = 0; v < numVertices; v++) {
    if (!visited[v] && dist[v] <= min) {
      min = dist[v];
      minIndex = v;
    }
  }
  return minIndex;
}

void printSolution(int dist[], int numVertices) {
  printf("Vertex \t Distance from source\n");
  for (int i = 0; i < numVertices; i++)
    printf("%d \t %d\n", i, dist[i]);
}

void dijkstra(struct Graph *graph, int src) {
  int dist[MAX_VERTICES];
  bool visited[MAX_VERTICES];

  for (int i = 0; i < graph->numVertices; i++) {
    dist[i] = INT_MAX;
    visited[i] = false;
  }
  dist[src] = 0;

  // one vertex gets locked in (visited) per round, so V-1 rounds
  // covers everyone reachable from src
  for (int count = 0; count < graph->numVertices - 1; count++) {
    int u = minDistance(dist, visited, graph->numVertices);
    if (u == -1)
      break;  // remaining vertices are unreachable, nothing more to do
    visited[u] = true;

    // relax every neighbor of u - if going through u beats what we
    // already had recorded for v, update it
    struct AdjNode *temp = graph->adjLists[u];
    while (temp != NULL) {
      int v = temp->vertex;
      if (!visited[v] && dist[u] != INT_MAX && dist[u] + temp->weight < dist[v])
        dist[v] = dist[u] + temp->weight;
      temp = temp->next;
    }
  }

  printSolution(dist, graph->numVertices);
}

int main() {
  struct Graph *graph = createGraph(5);
  addEdge(graph, 0, 1, 2);
  addEdge(graph, 0, 3, 6);
  addEdge(graph, 1, 2, 3);
  addEdge(graph, 1, 3, 8);
  addEdge(graph, 1, 4, 5);
  addEdge(graph, 2, 4, 7);
  addEdge(graph, 3, 4, 9);

  dijkstra(graph, 0);
  freeGraph(graph);
  return 0;
}
