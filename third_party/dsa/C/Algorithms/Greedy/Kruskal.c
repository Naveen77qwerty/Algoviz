// Kruskal's algorithm for Minimum Spanning Tree.
// Sort all edges cheapest first, then walk down the list adding an
// edge whenever it connects two components that aren't already joined
// (checked via union-find). Adding the globally cheapest edge that
// doesn't create a cycle is always safe - that's the cut property.
// O(E log E) for the sort, near-O(E) for the union-find part.
#include <stdio.h>
#include <stdlib.h>

#include "../../data_structures/non-linear/Graphs/WeightedGraph.c"

// find with no path compression - okay for the small demo graphs here
int find(int parent[], int i) {
  while (parent[i] != i)
    i = parent[i];
  return i;
}

// union by rank keeps the disjoint-set trees flat-ish
void unionSets(int parent[], int rank[], int x, int y) {
  if (rank[x] < rank[y]) {
    parent[x] = y;
  } else if (rank[x] > rank[y]) {
    parent[y] = x;
  } else {
    parent[y] = x;
    rank[x]++;
  }
}

int compareEdges(const void *a, const void *b) {
  return ((struct Edge *)a)->weight - ((struct Edge *)b)->weight;
}

void kruskal(struct Graph *graph) {
  // copy edges out so sorting doesn't mess with the graph's own array
  struct Edge sortedEdges[MAX_EDGES];
  for (int i = 0; i < graph->numEdges; i++)
    sortedEdges[i] = graph->edges[i];
  qsort(sortedEdges, graph->numEdges, sizeof(struct Edge), compareEdges);

  int parent[MAX_VERTICES], rank[MAX_VERTICES];
  for (int i = 0; i < graph->numVertices; i++) {
    parent[i] = i;
    rank[i] = 0;
  }

  int totalWeight = 0;
  int edgeCount = 0;

  // a spanning tree on V vertices always has exactly V-1 edges, so we
  // can stop early the moment we hit that count
  for (int i = 0; i < graph->numEdges && edgeCount < graph->numVertices - 1; i++) {
    struct Edge e = sortedEdges[i];
    int rootSrc = find(parent, e.src);
    int rootDest = find(parent, e.dest);

    // same root means src and dest are already connected - adding
    // this edge would just create a cycle, so skip it
    if (rootSrc != rootDest) {
      printf("%d - %d : %d\n", e.src, e.dest, e.weight);
      totalWeight += e.weight;
      unionSets(parent, rank, rootSrc, rootDest);
      edgeCount++;
    }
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

  kruskal(graph);
  freeGraph(graph);
  return 0;
}
