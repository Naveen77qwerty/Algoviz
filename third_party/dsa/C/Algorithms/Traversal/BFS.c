// Breadth-First Search on a graph stored as an adjacency list.
// Explores level by level using a FIFO queue, which is what guarantees
// we find the shortest path (in edge count) from start to everywhere
// reachable. O(V + E) since every vertex and edge is touched once.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "../../data_structures/non-linear/Graphs/AdjacencyListGraph.c"

// bare-bones linked-list queue, just enough to drive the BFS frontier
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

void BFS(struct Graph *graph, int start) {
  bool visited[MAX_VERTICES] = {false};
  struct Queue q;
  initQueue(&q);

  // mark visited the moment something's enqueued, not when it's dequeued -
  // otherwise the same vertex could get queued multiple times before it's processed
  visited[start] = true;
  enqueue(&q, start);

  while (!isQueueEmpty(&q)) {
    int curr = dequeue(&q);
    printf("%d ", curr);

    struct AdjNode *temp = graph->adjLists[curr];
    while (temp != NULL) {
      if (!visited[temp->vertex]) {
        visited[temp->vertex] = true;
        enqueue(&q, temp->vertex);
      }
      temp = temp->next;
    }
  }
  printf("\n");
}

int main() {
  struct Graph *graph = createGraph(6);
  addEdge(graph, 0, 1);
  addEdge(graph, 0, 2);
  addEdge(graph, 1, 3);
  addEdge(graph, 2, 3);
  addEdge(graph, 3, 4);
  addEdge(graph, 4, 5);

  printf("BFS from 0: ");
  BFS(graph, 0);
  freeGraph(graph);
  return 0;
}
