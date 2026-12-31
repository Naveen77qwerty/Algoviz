// Undirected, unweighted graph as an adjacency matrix. Checking or
// toggling "is there an edge between i and j" is O(1) since it's just
// an array lookup, but the matrix itself costs O(V^2) memory no matter
// how many edges actually exist - fine for dense graphs, wasteful for
// sparse ones (compare with AdjacencyListGraph.c).
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 100

struct Graph {
  int numVertices;
  int matrix[MAX_VERTICES][MAX_VERTICES];  // matrix[i][j] = 1 if an edge exists
};

struct Graph *createGraph(int numVertices) {
  if (numVertices < 0 || numVertices > MAX_VERTICES) {
    printf("Vertex count out of range\n");
    return NULL;
  }
  struct Graph *graph = (struct Graph *)malloc(sizeof(struct Graph));
  graph->numVertices = numVertices;
  for (int i = 0; i < numVertices; i++)
    for (int j = 0; j < numVertices; j++)
      graph->matrix[i][j] = 0;
  return graph;
}

// set both cells since the edge is undirected - the matrix is symmetric
void addEdge(struct Graph *graph, int src, int dest) {
  if (!graph || src < 0 || dest < 0 || src >= graph->numVertices || dest >= graph->numVertices ||
      src >= MAX_VERTICES || dest >= MAX_VERTICES) {
    printf("Vertex out of range\n");
    return;
  }

  graph->matrix[src][dest] = 1;
  graph->matrix[dest][src] = 1;
}

void display(struct Graph *graph) {
  for (int i = 0; i < graph->numVertices; i++) {
    for (int j = 0; j < graph->numVertices; j++)
      printf("%d ", graph->matrix[i][j]);
    printf("\n");
  }
}

// the graph is one block (its matrix cells live inside it), so one free releases it
void freeGraph(struct Graph *graph) { free(graph); }
