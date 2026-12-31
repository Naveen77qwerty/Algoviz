// Undirected, unweighted graph as an adjacency list - one linked list
// per vertex holding its neighbors. Much lighter on memory than an
// adjacency matrix for sparse graphs (O(V+E) space instead of O(V^2)),
// and addEdge/display both run in time proportional to the degree of
// the vertices touched rather than scanning every possible pair.
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 100

struct AdjNode {
  int vertex;
  struct AdjNode *next;
};

struct Graph {
  int numVertices;
  struct AdjNode *adjLists[MAX_VERTICES];  // adjLists[v] = head of v's neighbor list
};

struct AdjNode *createAdjNode(int vertex) {
  struct AdjNode *node = (struct AdjNode *)malloc(sizeof(struct AdjNode));
  node->vertex = vertex;
  node->next = NULL;
  return node;
}

struct Graph *createGraph(int numVertices) {
  if (numVertices < 0 || numVertices > MAX_VERTICES) {
    printf("Vertex count out of range\n");
    return NULL;
  }
  struct Graph *graph = (struct Graph *)malloc(sizeof(struct Graph));
  graph->numVertices = numVertices;
  for (int i = 0; i < numVertices; i++)
    graph->adjLists[i] = NULL;
  return graph;
}

// undirected means every edge has to be recorded on both ends -
// add dest to src's list and src to dest's list
void addEdge(struct Graph *graph, int src, int dest) {
  if (!graph || src < 0 || dest < 0 || src >= graph->numVertices || dest >= graph->numVertices ||
      src >= MAX_VERTICES || dest >= MAX_VERTICES) {
    printf("Vertex out of range\n");
    return;
  }

  struct AdjNode *node = createAdjNode(dest);
  node->next = graph->adjLists[src];
  graph->adjLists[src] = node;

  node = createAdjNode(src);
  node->next = graph->adjLists[dest];
  graph->adjLists[dest] = node;
}

void display(struct Graph *graph) {
  for (int i = 0; i < graph->numVertices; i++) {
    printf("%d: ", i);
    struct AdjNode *temp = graph->adjLists[i];
    while (temp != NULL) {
      printf("%d ", temp->vertex);
      temp = temp->next;
    }
    printf("\n");
  }
}

// frees every neighbor list, then the graph itself
void freeGraph(struct Graph *graph) {
  for (int i = 0; i < graph->numVertices; i++) {
    struct AdjNode *node = graph->adjLists[i];
    while (node != NULL) {
      struct AdjNode *next = node->next;
      free(node);
      node = next;
    }
  }
  free(graph);
}
