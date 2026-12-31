// Topological Sort via Kahn's algorithm - repeatedly peel off vertices that
// have no remaining incoming edges (in-degree 0), since a vertex with
// nothing left pointing into it can safely go next in the ordering. Removing
// a vertex drops the in-degree of everything it points to, which can free up
// new vertices to peel off next - a BFS-style frontier driven by a queue
// instead of a stack. Only works on a directed acyclic graph (DAG): if fewer
// than numVertices vertices ever get peeled off, a cycle is blocking the
// rest and no valid ordering exists. O(V + E), same as BFS/DFS.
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

// bare-bones linked-list queue, just enough to drive the zero-in-degree frontier
struct QNode {
  int vertex;
  struct QNode *next;
};

struct Queue {
  struct QNode *front, *rear;
};

void initQueue(struct Queue *q) { q->front = q->rear = NULL; }

bool isQueueEmpty(struct Queue *q) { return q->front == NULL; }

void enqueue(struct Queue *q, int vertex) {
  struct QNode *newNode = (struct QNode *)malloc(sizeof(struct QNode));
  newNode->vertex = vertex;
  newNode->next = NULL;
  if (q->rear == NULL) {
    q->front = q->rear = newNode;
    return;
  }
  q->rear->next = newNode;
  q->rear = newNode;
}

int dequeue(struct Queue *q) {
  struct QNode *temp = q->front;
  int vertex = temp->vertex;
  q->front = q->front->next;
  if (q->front == NULL)
    q->rear = NULL;
  free(temp);
  return vertex;
}

void topologicalSort(struct Graph *graph) {
  int inDegree[MAX_VERTICES] = {0};

  // an edge u -> v means v gains one incoming edge
  for (int u = 0; u < graph->numVertices; u++) {
    struct AdjNode *temp = graph->adjLists[u];
    while (temp != NULL) {
      inDegree[temp->vertex]++;
      temp = temp->next;
    }
  }

  struct Queue q;
  initQueue(&q);
  for (int v = 0; v < graph->numVertices; v++)
    if (inDegree[v] == 0)
      enqueue(&q, v);

  int visitedCount = 0;
  while (!isQueueEmpty(&q)) {
    int u = dequeue(&q);
    printf("%d ", u);
    visitedCount++;

    // removing u frees up any neighbor whose last incoming edge was from u
    struct AdjNode *temp = graph->adjLists[u];
    while (temp != NULL) {
      if (--inDegree[temp->vertex] == 0)
        enqueue(&q, temp->vertex);
      temp = temp->next;
    }
  }
  printf("\n");

  // fewer vertices output than exist means some are stuck in a cycle and
  // never reached in-degree 0
  if (visitedCount != graph->numVertices)
    printf("Graph has a cycle, no valid topological ordering exists\n");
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
