// Bare-bones FIFO queue on a singly linked list, no tail pointer at all.
// That keeps the struct dead simple but means enqueue has to walk the
// whole list every time to find the end - O(n) instead of the O(1) you'd
// get by tracking a tail (see CircularQueue.c for that version). dequeue
// stays O(1) since removing from the front never needs a lookup.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct Node {
  int data;
  struct Node *next;
};

struct Node *createNode(int value) {
  struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
  newNode->data = value;
  newNode->next = NULL;
  return newNode;
}

struct Node *enqueue(struct Node *head, int value) {
  struct Node *newNode = createNode(value);
  if (head == NULL)
    return newNode;
  // no tail pointer means we have to walk to the end every single time
  struct Node *temp = head;
  while (temp->next != NULL)
    temp = temp->next;
  temp->next = newNode;
  return head;
}

struct Node *dequeue(struct Node *head) {
  if (head == NULL)
    return NULL;
  if (head->next == NULL) {
    printf("Deleted value: %d\n", head->data);
    free(head);
    return NULL;
  }
  struct Node *temp = head;
  head = head->next;
  printf("Deleted value: %d\n", temp->data);
  free(temp);
  return head;
}

int getSize(struct Node *head) {
  int count = 0;
  while (head != NULL) {
    count++;
    head = head->next;
  }
  return count;
}

int front(struct Node *head) {
  if (head == NULL) {
    printf("List empty\n");
    return -1;
  }
  return head->data;
}

void display(struct Node *head) {
  while (head != NULL) {
    printf("%d -> ", head->data);
    head = head->next;
  }
  printf("NULL\n");
}

bool isEmpty(struct Node *head) { return head == NULL; }

// frees every node, front to back
void freeQueue(struct Node *head) {
  while (head != NULL) {
    struct Node *next = head->next;
    free(head);
    head = next;
  }
}
