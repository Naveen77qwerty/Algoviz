// Topological sort via DFS - run a DFS from every unvisited vertex and, the
// moment a vertex finishes (all its descendants are done), push it onto a
// stack. A vertex only finishes after everything it points to has already
// finished, so popping the stack front to back yields an order where every
// edge u -> v has u appearing before v. Only works on a directed acyclic
// graph (DAG); a cycle would need a vertex to finish before itself. O(V + E).
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 100

struct AdjNode {
  int vertex;
  struct AdjNode *next;
};

struct Graph {
  int numVertices;
  struct AdjNode *adjLists[MAX_VERTICES];  // adjLists[v] = head of v's outgoing-edge list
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

// directed: unlike an undirected graph, the edge only goes in src's list
void addEdge(struct Graph *graph, int src, int dest) {
  if (!graph || src < 0 || dest < 0 || src >= graph->numVertices || dest >= graph->numVertices ||
      src >= MAX_VERTICES || dest >= MAX_VERTICES) {
    printf("Vertex out of range\n");
    return;
  }

  struct AdjNode *node = createAdjNode(dest);
  node->next = graph->adjLists[src];
  graph->adjLists[src] = node;
}

// visits every descendant of vertex first, then pushes vertex - so the stack
// fills in reverse finishing order (last finished ends up on top)
void topologicalSortUtil(struct Graph *graph, int vertex, bool *visited,
                          int *stack, int *stackTop) {
  visited[vertex] = true;

  struct AdjNode *temp = graph->adjLists[vertex];
  while (temp != NULL) {
    if (!visited[temp->vertex])
      topologicalSortUtil(graph, temp->vertex, visited, stack, stackTop);
    temp = temp->next;
  }

  stack[(*stackTop)++] = vertex;
}

void topologicalSort(struct Graph *graph) {
  bool visited[MAX_VERTICES] = {false};
  int stack[MAX_VERTICES];
  int stackTop = 0;

  for (int v = 0; v < graph->numVertices; v++)
    if (!visited[v])
      topologicalSortUtil(graph, v, visited, stack, &stackTop);

  // popping front to back reverses finishing order into a valid ordering
  for (int i = stackTop - 1; i >= 0; i--)
    printf("%d ", stack[i]);
  printf("\n");
}

// frees every edge list, then the graph itself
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

int main() {
  struct Graph *graph = createGraph(6);
  addEdge(graph, 5, 2);
  addEdge(graph, 5, 0);
  addEdge(graph, 4, 0);
  addEdge(graph, 4, 1);
  addEdge(graph, 2, 3);
  addEdge(graph, 3, 1);

  topologicalSort(graph);
  freeGraph(graph);
  return 0;
}
