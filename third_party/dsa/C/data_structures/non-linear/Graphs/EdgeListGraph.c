// Graph as a flat list of edges - about the simplest representation
// there is. Adding an edge is O(1) (just append), but there's no way
// to jump to "all neighbors of vertex v" without scanning the whole
// list, so it's a poor fit for traversal algorithms. Where this shape
// shines is edge-centric algorithms like Kruskal's MST, which just
// wants to sort all edges and doesn't care about per-vertex lookups.
#include <stdio.h>
#include <stdlib.h>

#define MAX_EDGES 1000

struct Edge {
  int src, dest;
};

struct Graph {
  int numVertices;
  int numEdges;
  struct Edge edges[MAX_EDGES];
};

struct Graph *createGraph(int numVertices) {
  if (numVertices < 0) {  // as the other graph files: addEdge() takes NULL as no graph
    printf("Invalid number of vertices\n");
    return NULL;
  }
  struct Graph *graph = (struct Graph *)malloc(sizeof(struct Graph));
  graph->numVertices = numVertices;
  graph->numEdges = 0;
  return graph;
}

void addEdge(struct Graph *graph, int src, int dest) {
  if (!graph || src < 0 || dest < 0 || src >= graph->numVertices || dest >= graph->numVertices) {
    printf("Vertex out of range\n");
    return;
  }
  if (graph->numEdges >= MAX_EDGES) {
    printf("Edge capacity reached\n");
    return;
  }

  graph->edges[graph->numEdges].src = src;
  graph->edges[graph->numEdges].dest = dest;
  graph->numEdges++;
}

void display(struct Graph *graph) {
  for (int i = 0; i < graph->numEdges; i++)
    printf("%d - %d\n", graph->edges[i].src, graph->edges[i].dest);
}

// the graph is one block (its edges live inside it), so one free releases it
void freeGraph(struct Graph *graph) { free(graph); }
