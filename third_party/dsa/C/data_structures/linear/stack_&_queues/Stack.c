// LIFO stack on a singly linked list - head IS the top, so push/pop only
// ever touch the front node and stay O(1). No tail pointer needed since
// we never care about the far end.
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

struct Node *push(struct Node *head, int value) {
  struct Node *newNode = createNode(value);
  newNode->next = head;  // new node takes over as the top
  head = newNode;
  return head;
}

struct Node *pop(struct Node *head) {
  if (head == NULL)
    return NULL;
  if (head->next == NULL) {
    printf("Deleted value: %d\n", head->data);
    free(head);
    return NULL;
  }
  struct Node *tempNode = head;
  head = head->next;
  printf("Deleted value: %d\n", tempNode->data);
  free(tempNode);
  return head;
}
bool isEmpty(struct Node *head) { return head == NULL; }
int getSize(struct Node *head) {
  int count = 0;
  while (head != NULL) {
    count++;
    head = head->next;
  }
  return count;
}

int top(struct Node *head) {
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

// frees every node, front to back
void freeStack(struct Node *head) {
  while (head != NULL) {
    struct Node *next = head->next;
    free(head);
    head = next;
  }
}
