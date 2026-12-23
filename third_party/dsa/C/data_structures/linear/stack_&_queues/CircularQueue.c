// FIFO queue built on a circular linked list. Being circular isn't
// really needed for FIFO semantics here (a plain singly linked list
// with head+tail would do just as well) but it does mean tail->next
// always has somewhere valid to point, which keeps enqueue/dequeue
// tidy. Both are O(1) thanks to keeping a tail pointer around.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct Node {
  int data;
  struct Node *next;
};

struct CircularQueue {
  struct Node *head;
  struct Node *tail;
  int size;
};

struct CircularQueue initQueue() {
  struct CircularQueue queue = {NULL, NULL, 0};
  return queue;
}

struct Node *createNode(int data) {
  struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
  newNode->data = data;
  newNode->next = NULL;
  return newNode;
}

// always adds behind the tail - that's the "in" side of FIFO
struct Node *enqueue(struct CircularQueue *queue, int data) {
  struct Node *newNode = createNode(data);
  if (queue->head == NULL) {
    queue->head = queue->tail = newNode;
    newNode->next = newNode;
  } else {
    queue->tail->next = newNode;
    newNode->next = queue->head;  // keep the ring closed
    queue->tail = newNode;
  }
  queue->size++;
  return queue->head;
}

// always removes from the head - the "out" side of FIFO
struct Node *dequeue(struct CircularQueue *queue) {
  if (queue->head == NULL)
    return NULL;
  if (queue->head == queue->tail) {
    printf("Deleted data : %d\n", queue->head->data);
    free(queue->head);
    queue->head = queue->tail = NULL;
    queue->size--;
    return NULL;
  }
  struct Node *tempNode = queue->head;
  queue->head = queue->head->next;
  queue->tail->next = queue->head;  // ring stays closed after head moves
  printf("Deleted data : %d\n", tempNode->data);
  free(tempNode);
  queue->size--;
  return queue->head;
}

void display(struct CircularQueue *queue) {
  if (queue->head == NULL) {
    printf("Empty\n");
    return;
  }
  struct Node *tempNode = queue->head;
  do {
    printf("%d -> ", tempNode->data);
    tempNode = tempNode->next;
  } while (tempNode != queue->head);
  printf("(back to head)\n");
}
int front(struct CircularQueue *queue) {
  if (queue->head == NULL) {
    printf("queue empty\n");
    return -1;
  }
  return queue->head->data;
}

int back(struct CircularQueue *queue) {
  if (queue->tail == NULL) {
    printf("queue empty\n");
    return -1;
  }
  return queue->tail->data;
}

int getSize(struct CircularQueue *queue) { return queue->size; }

bool isEmpty(struct CircularQueue *queue) { return queue->head == NULL; }

// frees every node: the ring is cut at the tail first, so the walk ends at NULL
void freeQueue(struct CircularQueue *queue) {
  if (queue->head == NULL)
    return;
  queue->tail->next = NULL;
  struct Node *node = queue->head;
  while (node != NULL) {
    struct Node *next = node->next;
    free(node);
    node = next;
  }
  queue->head = queue->tail = NULL;
  queue->size = 0;
}
