// Same idea as AdjacencyListGraph.c but each entry also carries the
// weight of the edge, which is what algorithms like Dijkstra/Prim
// actually need - they don't just want to know "is there an edge" but
// "how much does it cost". Still O(V+E) space, still undirected so
// every edge shows up in both endpoints' lists.
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 100

struct AdjNode {
  int vertex;
  int weight;
  struct AdjNode *next;
};

struct Graph {
  int numVertices;
  struct AdjNode *adjLists[MAX_VERTICES];
};

struct AdjNode *createAdjNode(int vertex, int weight) {
  struct AdjNode *node = (struct AdjNode *)malloc(sizeof(struct AdjNode));
  node->vertex = vertex;
  node->weight = weight;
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

// record the edge on both endpoints, same weight both directions since
// it's undirected
void addEdge(struct Graph *graph, int src, int dest, int weight) {
  if (!graph || src < 0 || dest < 0 || src >= graph->numVertices || dest >= graph->numVertices ||
      src >= MAX_VERTICES || dest >= MAX_VERTICES) {
    printf("Vertex out of range\n");
    return;
  }

  struct AdjNode *node = createAdjNode(dest, weight);
  node->next = graph->adjLists[src];
  graph->adjLists[src] = node;

  node = createAdjNode(src, weight);
  node->next = graph->adjLists[dest];
  graph->adjLists[dest] = node;
}

void display(struct Graph *graph) {
  for (int i = 0; i < graph->numVertices; i++) {
    printf("%d: ", i);
    struct AdjNode *temp = graph->adjLists[i];
    while (temp != NULL) {
      printf("(%d, %d) ", temp->vertex, temp->weight);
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
