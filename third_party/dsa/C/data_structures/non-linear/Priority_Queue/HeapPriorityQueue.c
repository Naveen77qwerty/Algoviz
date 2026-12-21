// Binary max-heap stored flat in an array - no pointers needed because
// the tree shape is implicit: node i's children live at 2i+1 and 2i+2,
// its parent at (i-1)/2. Keeping the heap property (every node >= its
// children) means peekMax is O(1) and insert/extractMax are O(log n)
// thanks to heapifyUp/heapifyDown only ever needing to fix one root-to-leaf
// path, not the whole array.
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

void swap(int *a, int *b) {
  int temp = *a;
  *a = *b;
  *b = temp;
}

// bubble a newly inserted value up toward the root as long as it's
// bigger than its parent - stops as soon as the heap property holds
void heapifyUp(struct PriorityQueue *pq, int index) {
  while (index > 0) {
    int parent = (index - 1) / 2;
    if (pq->arr[index] <= pq->arr[parent])
      break;
    swap(&pq->arr[index], &pq->arr[parent]);
    index = parent;
  }
}

// sink a value down toward the leaves after the root gets replaced -
// always swap with the bigger child so the heap property holds at
// every level on the way down
void heapifyDown(struct PriorityQueue *pq, int index) {
  while (true) {
    int left = 2 * index + 1;
    int right = 2 * index + 2;
    int largest = index;

    if (left < pq->size && pq->arr[left] > pq->arr[largest])
      largest = left;
    if (right < pq->size && pq->arr[right] > pq->arr[largest])
      largest = right;

    if (largest == index)
      break;

    swap(&pq->arr[index], &pq->arr[largest]);
    index = largest;
  }
}

// drop the new value at the next free slot (keeps the tree complete)
// then let heapifyUp walk it up to where it belongs
bool insert(struct PriorityQueue *pq, int value) {
  if (isFull(pq)) {
    printf("Queue is full\n");
    return false;
  }
  pq->arr[pq->size] = value;
  heapifyUp(pq, pq->size);
  pq->size++;
  return true;
}

int peekMax(struct PriorityQueue *pq) {
  if (isEmpty(pq)) {
    printf("Queue is empty\n");
    return -1;
  }
  return pq->arr[0];
}

int extractMax(struct PriorityQueue *pq) {
  if (isEmpty(pq)) {
    printf("Queue is empty\n");
    return -1;
  }
  // the classic heap-extract trick: move the last element to the root
  // (avoids leaving a hole) and sink it back down to restore the heap
  int maxValue = pq->arr[0];
  pq->arr[0] = pq->arr[pq->size - 1];
  pq->size--;
  heapifyDown(pq, 0);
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
