// Multithreaded Merge Sort (POSIX threads).
// Merge sort's two recursive halves are independent, so they can be
// sorted at the same time. Each call below hands its left half to a new
// thread and sorts the right half itself, then joins and merges. Spawning
// a thread per tiny sub-array would cost more than it saves, so below a
// depth limit (or size cutoff) it falls back to plain sequential sorting.
// Same O(n log n) work, but wall-clock time drops with more cores.
// Compile with: gcc -pthread MultithreadedMergeSort.c
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_DEPTH 3  // up to 2^3 = 8 concurrent leaf sorts

/** Work item for one merge-sort thread: the range to sort and the recursion depth. */
struct Task {
  int *arr;
  int left, right;
  int depth;
};

/**
 * Merges the sorted ranges arr[left..mid] and arr[mid+1..right] (stable).
 *
 * @param arr array holding both ranges
 * @param left start of the first range
 * @param mid end of the first range
 * @param right end of the second range
 */
void merge(int arr[], int left, int mid, int right) {
  int n1 = mid - left + 1, n2 = right - mid;
  int *L = malloc(n1 * sizeof(int));
  int *R = malloc(n2 * sizeof(int));
  for (int i = 0; i < n1; i++)
    L[i] = arr[left + i];
  for (int j = 0; j < n2; j++)
    R[j] = arr[mid + 1 + j];

  int i = 0, j = 0, k = left;
  while (i < n1 && j < n2)
    arr[k++] = (L[i] <= R[j]) ? L[i++] : R[j++];  // <= keeps it stable
  while (i < n1)
    arr[k++] = L[i++];
  while (j < n2)
    arr[k++] = R[j++];

  free(L);
  free(R);
}

/**
 * Sorts a range, sorting the left half on a new thread while depth <
 * MAX_DEPTH, then merges.
 *
 * @param args pointer to a Task describing the range and current depth
 * @return NULL (required by the pthread signature)
 */
void *mergeSort(void *args) {
  struct Task *t = args;
  if (t->left >= t->right)
    return NULL;

  int mid = t->left + (t->right - t->left) / 2;
  struct Task leftTask = {t->arr, t->left, mid, t->depth + 1};
  struct Task rightTask = {t->arr, mid + 1, t->right, t->depth + 1};

  if (t->depth < MAX_DEPTH) {
    pthread_t thread;
    pthread_create(&thread, NULL, mergeSort, &leftTask);
    mergeSort(&rightTask);  // this thread does the other half itself
    pthread_join(thread, NULL);
  } else {
    mergeSort(&leftTask);
    mergeSort(&rightTask);
  }

  merge(t->arr, t->left, mid, t->right);
  return NULL;
}

int main() {
  int arr[] = {38, 27, 43, 3, 9, 82, 10, 55, 1, 64, 21, 7, 99, 14, 30, 5};
  int n = sizeof(arr) / sizeof(arr[0]);

  printf("Before:");
  for (int i = 0; i < n; i++)
    printf(" %d", arr[i]);

  struct Task root = {arr, 0, n - 1, 0};
  mergeSort(&root);

  printf("\nAfter: ");
  for (int i = 0; i < n; i++)
    printf(" %d", arr[i]);
  printf("\n");
  return 0;
}
