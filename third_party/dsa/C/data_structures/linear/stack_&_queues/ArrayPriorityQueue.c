// Priority queue backed by a plain unsorted array. Insert is O(1) since
// we just drop the value at the end, but that pushes the cost onto
// peekMax/extractMax which both have to scan the whole array to find
// the max - O(n). A real priority queue would use a heap to get both
// operations down to O(log n), this version trades that for simplicity.
#include <stdbool.h>
#include <stdio.h>

#define MAX 100

struct PriorityQueue {
  int arr[MAX];
  int size;
};

void initQueue(struct PriorityQueue *pq) { pq->size = 0; }

bool isEmpty(struct PriorityQueue *pq) { return pq->size == 0; }

bool isFull(struct PriorityQueue *pq) { return pq->size == MAX; }

bool insert(struct PriorityQueue *pq, int value) {
  if (isFull(pq)) {
    printf("Queue is full\n");
    return false;
  }
  pq->arr[pq->size++] = value;
  return true;
}

int peekMax(struct PriorityQueue *pq) {
  if (isEmpty(pq)) {
    printf("Queue is empty\n");
    return -1;
  }
  int maxIndex = 0;
  for (int i = 1; i < pq->size; i++)
    if (pq->arr[i] > pq->arr[maxIndex])
      maxIndex = i;
  return pq->arr[maxIndex];
}

int extractMax(struct PriorityQueue *pq) {
  if (isEmpty(pq)) {
    printf("Queue is empty\n");
    return -1;
  }
  int maxIndex = 0;
  for (int i = 1; i < pq->size; i++)
    if (pq->arr[i] > pq->arr[maxIndex])
      maxIndex = i;

  int maxValue = pq->arr[maxIndex];
  // shift everything after the max left by one to fill the gap and
  // keep the array packed with no holes
  for (int i = maxIndex; i < pq->size - 1; i++)
    pq->arr[i] = pq->arr[i + 1];
  pq->size--;
  return maxValue;
}

void display(struct PriorityQueue *pq) {
  if (isEmpty(pq)) {
    printf("Queue is empty\n");
    return;
  }
  for (int i = 0; i < pq->size; i++)
    printf("%d ", pq->arr[i]);
  printf("\n");
}
