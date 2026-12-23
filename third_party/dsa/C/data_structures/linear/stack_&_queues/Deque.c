// Double-ended queue: push/pop from either end. Built on a doubly
// linked list (not circular) so we need both Front and Rear pointers
// tracked explicitly - without prev links, deleteRear would need an
// O(n) walk to find the new rear, which defeats the point of a deque.
// All four core ops (insert/delete at front/rear) are O(1).
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct Node {
  int data;
  struct Node *next;
  struct Node *prev;
};

struct Deque {
  struct Node *Front;
  struct Node *Rear;
  int size;
};

struct Deque initList() {
  struct Deque dq = {NULL, NULL, 0};
  return dq;
}

struct Node *createNode(int value) {
  struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
  newNode->data = value;
  newNode->next = newNode->prev = NULL;
  return newNode;
}

struct Node *insertFront(struct Deque *dq, int value) {
  struct Node *newNode = createNode(value);
  if (dq->Front == NULL)
    dq->Front = dq->Rear = newNode;
  else {
    newNode->next = dq->Front;
    dq->Front->prev = newNode;
    dq->Front = newNode;
  }
  dq->size++;
  return newNode;
}

struct Node *insertRear(struct Deque *dq, int value) {
  struct Node *newNode = createNode(value);
  if (dq->Front == NULL)
    dq->Front = dq->Rear = newNode;
  else {
    dq->Rear->next = newNode;
    newNode->prev = dq->Rear;
    dq->Rear = newNode;
  }
  dq->size++;
  return newNode;
}

struct Node *deleteFront(struct Deque *dq) {
  if (dq->Front == NULL) {
    printf("Deque is empty\n");
    return NULL;
  }

  struct Node *tempNode = dq->Front;
  dq->Front = dq->Front->next;

  // if there's a new front, sever its prev link so it doesn't point
  // at freed memory; if not, the deque is now empty and Rear must not
  // point at the freed node either
  if (dq->Front != NULL)
    dq->Front->prev = NULL;
  else
    dq->Rear = NULL;
  printf("Deleted value: %d\n", tempNode->data);
  free(tempNode);
  dq->size--;
  return dq->Front;
}

struct Node *deleteRear(struct Deque *dq) {
  if (dq->Front == NULL) {
    printf("Deque is empty\n");
    return NULL;
  }

  struct Node *tempNode = dq->Rear;
  dq->Rear = dq->Rear->prev;

  // mirror of deleteFront - having prev pointers is what makes this
  // O(1) instead of having to walk from Front to find the new rear
  if (dq->Rear != NULL)
    dq->Rear->next = NULL;
  else
    dq->Front = NULL;
  printf("Deleted value: %d\n", tempNode->data);
  free(tempNode);
  dq->size--;
  return dq->Rear;
}

void traverseForward(struct Deque *dq) {
  struct Node *tempNode = dq->Front;
  while (tempNode != NULL) {
    printf("%d <-> ", tempNode->data);
    tempNode = tempNode->next;
  }
  printf("NULL\n");
}

void traverseBackward(struct Deque *dq) {
  struct Node *tempNode = dq->Rear;
  while (tempNode != NULL) {
    printf("%d <-> ", tempNode->data);
    tempNode = tempNode->prev;
  }
  printf("NULL\n");
}

int getSize(struct Deque *dq) { return dq->size; }

int getfront(struct Deque *dq) {
  if (dq->Front == NULL) {
    printf("List empty\n");
    return -1;
  }
  return dq->Front->data;
}

int getRear(struct Deque *dq) {
  if (dq->Rear == NULL) {
    printf("List empty\n");
    return -1;
  }
  return dq->Rear->data;
}

bool isEmpty(struct Deque *dq) { return dq->Front == NULL; }

// frees every node, front to back, and leaves the deque empty
void freeDeque(struct Deque *dq) {
  struct Node *node = dq->Front;
  while (node != NULL) {
    struct Node *next = node->next;
    free(node);
    node = next;
  }
  dq->Front = dq->Rear = NULL;
  dq->size = 0;
}
