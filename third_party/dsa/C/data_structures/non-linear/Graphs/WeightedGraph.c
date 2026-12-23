// Weighted version of EdgeListGraph.c - flat array of (src, dest, weight)
// triples. Same tradeoff as the unweighted edge list: cheap to append
// and easy to sort by weight (which is exactly what Kruskal's algorithm
// wants), but useless if you need fast per-vertex neighbor lookups.
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 100
#define MAX_EDGES 1000

struct Edge {
  int src, dest, weight;
};

struct Graph {
  int numVertices;
  int numEdges;
  struct Edge edges[MAX_EDGES];
};

struct Graph *createGraph(int numVertices) {
  struct Graph *graph = (struct Graph *)malloc(sizeof(struct Graph));
  graph->numVertices = numVertices;
  graph->numEdges = 0;
  return graph;
}

void addEdge(struct Graph *graph, int src, int dest, int weight) {
  graph->edges[graph->numEdges].src = src;
  graph->edges[graph->numEdges].dest = dest;
  graph->edges[graph->numEdges].weight = weight;
  graph->numEdges++;
}

void display(struct Graph *graph) {
  for (int i = 0; i < graph->numEdges; i++)
    printf("%d - %d : %d\n", graph->edges[i].src, graph->edges[i].dest, graph->edges[i].weight);
}

// the graph is one block (its edges live inside it), so one free releases it
void freeGraph(struct Graph *graph) { free(graph); }
