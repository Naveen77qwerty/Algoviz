// Circular singly linked list - the tail's next pointer loops back to
// head instead of terminating in NULL. That makes "back to the start"
// traversal cheap and lets insertLast be O(1) since we always keep a
// tail pointer around, but every deletion still needs to know the node
// *before* the one it's removing (no prev pointer to shortcut with), so
// those stay O(n) except for deleteFirst.
#include <stdio.h>
#include <stdlib.h>

struct Node {
  int data;
  struct Node *next;
};

struct SinglyCircularLinkedList {
  struct Node *head;
  struct Node *tail;
  int size;
};

// declared here because functions above its definition call it
struct Node *search(struct SinglyCircularLinkedList *list, int searchData);

struct SinglyCircularLinkedList initList() {
  struct SinglyCircularLinkedList list = {NULL, NULL, 0};
  return list;
}

struct Node *createNode(int value) {
  struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));
  newNode->data = value;
  newNode->next = NULL;
  return newNode;
}

struct Node *insertFirst(struct SinglyCircularLinkedList *list, int value) {
  struct Node *newNode = createNode(value);
  if (list->head == NULL) {
    // lone node points to itself - that's the ring closing on itself
    list->head = list->tail = newNode;
    newNode->next = newNode;
  } else {
    // new node goes before the old head, but tail still has to point at it
    newNode->next = list->head;
    list->tail->next = newNode;
    list->head = newNode;
  }
  list->size++;
  return list->head;
}

struct Node *insertLast(struct SinglyCircularLinkedList *list, int value) {
  struct Node *newNode = createNode(value);
  if (list->head == NULL) {
    list->head = list->tail = newNode;
    newNode->next = newNode;
  } else {
    list->tail->next = newNode;
    newNode->next = list->head;
    list->tail = newNode;
  }
  list->size++;
  return list->head;
}

struct Node *insertAt(struct SinglyCircularLinkedList *list, int position,
                      int value) {
  if (position < 0 || position > list->size) {
    printf("Invalid position\n");
    return list->head;
  }
  if (position == 0) {
    return insertFirst(list, value);
  }
  if (position == list->size) {
    return insertLast(list, value);
  }
  struct Node *tempNode = list->head;
  for (int i = 0; i < position - 1; i++) {
    tempNode = tempNode->next;
  }
  struct Node *newNode = createNode(value);
  newNode->next = tempNode->next;
  tempNode->next = newNode;
  list->size++;
  return list->head;
}

struct Node *deleteFirst(struct SinglyCircularLinkedList *list) {
  if (list->head == NULL)
    return NULL;
  if (list->head == list->tail) {
    // last node standing - removing it leaves an empty list
    printf("Deleted value : %d\n", list->head->data);
    free(list->head);
    list->head = list->tail = NULL;
    list->size--;
    return NULL;
  }
  struct Node *tempNode = list->head;
  list->head = list->head->next;
  list->tail->next = list->head;  // keep the ring closed after head moves
  printf("Deleted value : %d\n", tempNode->data);
  free(tempNode);
  list->size--;
  return list->head;
}

struct Node *deleteLast(struct SinglyCircularLinkedList *list) {
  if (list->head == NULL)
    return NULL;
  if (list->head == list->tail) {
    printf("Deleted value : %d\n", list->head->data);
    free(list->head);
    list->head = list->tail = NULL;
    list->size--;
    return NULL;
  }
  // no prev pointer, so we have to walk from head to find the node
  // right before tail - that's the O(n) cost of removing from the end
  struct Node *tempNode = list->head;
  while (tempNode->next != list->tail)
    tempNode = tempNode->next;
  printf("Deleted value : %d\n", list->tail->data);
  free(list->tail);
  list->tail = tempNode;
  list->tail->next = list->head;
  list->size--;
  return list->head;
}

struct Node *deleteAt(struct SinglyCircularLinkedList *list, int position) {
  if (list->head == NULL)
    return NULL;
  if (position < 0 || position >= list->size) {
    printf("Invalid position\n");
    return list->head;
  }
  if (position == 0)
    return deleteFirst(list);

  struct Node *tempNode = list->head;
  int count = 0;
  while (count < position - 1 && tempNode->next != list->head) {
    tempNode = tempNode->next;
    count++;
  }

  struct Node *toDelete = tempNode->next;
  tempNode->next = toDelete->next;

  if (toDelete == list->tail) {
    list->tail = tempNode;
  }

  printf("Deleted value : %d\n", toDelete->data);
  free(toDelete);
  list->size--;
  return list->head;
}

void isEmpty(struct SinglyCircularLinkedList *list) {
  printf("List %s empty\n", list->head ? "isn't" : "is");
}

void traverse(struct SinglyCircularLinkedList *list) {
  if (list->head == NULL) {
    printf("Empty\n");
    return;
  }
  // do/while because checking "tempNode != list->head" up front would
  // immediately be true and print nothing
  struct Node *tempNode = list->head;
  do {
    printf("%d -> ", tempNode->data);
    tempNode = tempNode->next;
  } while (tempNode != list->head);
  printf("(back to head)\n");
}

int size(struct SinglyCircularLinkedList *list) { return list->size; }

struct Node *update(struct SinglyCircularLinkedList *list, int updateVal,
                    int newData) {
  struct Node *tempNode = search(list, updateVal);
  if (tempNode != NULL) {
    tempNode->data = newData;
    return tempNode;
  }
  return NULL;
}

struct Node *search(struct SinglyCircularLinkedList *list, int searchData) {
  if (list->head == NULL) {
    printf("Empty\n");
    return NULL;
  }
  int pos = 0;
  struct Node *tempNode = list->head;
  do {
    if (tempNode->data == searchData) {
      printf("Data %d found at position %d\n", tempNode->data, pos);
      return tempNode;
    }
    pos++;
    tempNode = tempNode->next;
  } while (tempNode != list->head);
  printf("Data %d not found\n", searchData);
  return NULL;
}

// frees every node: the ring is cut at the tail first, so the walk ends at NULL
void freeList(struct SinglyCircularLinkedList *list) {
  if (list->head == NULL)
    return;
  list->tail->next = NULL;
  struct Node *node = list->head;
  while (node != NULL) {
    struct Node *next = node->next;
    free(node);
    node = next;
  }
  list->head = list->tail = NULL;
  list->size = 0;
}
