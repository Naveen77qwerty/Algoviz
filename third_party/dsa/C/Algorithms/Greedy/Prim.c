// Prim's algorithm for Minimum Spanning Tree.
// Unlike Kruskal, this grows a single tree outward: start from one
// vertex, and at every step add the cheapest edge that has exactly
// one endpoint already in the tree. Same cut-property guarantee as
// Kruskal, just built incrementally. This version scans all edges
// each round to find the crossing minimum, so it's O(V*E) - a real
// implementation would use a priority queue keyed on edge weight.
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

#include "../../data_structures/non-linear/Graphs/WeightedGraph.c"

void prim(struct Graph *graph) {
  bool visited[MAX_VERTICES] = {false};
  visited[0] = true;  // arbitrary starting vertex, doesn't affect the result

  int totalWeight = 0;
  int edgeCount = 0;

  // tree has V-1 edges once complete
  while (edgeCount < graph->numVertices - 1) {
    int minWeight = INT_MAX;
    int minSrc = -1, minDest = -1;

    // "crossing" edge = exactly one endpoint visited, i.e. it bridges
    // the current tree to the outside - that's the only kind of edge
    // we're allowed to add without breaking the tree structure
    for (int i = 0; i < graph->numEdges; i++) {
      struct Edge e = graph->edges[i];
      if (visited[e.src] != visited[e.dest] && e.weight < minWeight) {
        minWeight = e.weight;
        minSrc = visited[e.src] ? e.src : e.dest;
        minDest = visited[e.src] ? e.dest : e.src;
      }
    }

    if (minSrc == -1)
      break;  // graph isn't connected, no more crossing edges left

    printf("%d - %d : %d\n", minSrc, minDest, minWeight);
    visited[minDest] = true;
    totalWeight += minWeight;
    edgeCount++;
  }

  printf("Total weight: %d\n", totalWeight);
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

  prim(graph);
  freeGraph(graph);
  return 0;
}
