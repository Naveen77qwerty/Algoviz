// Iterative Quick Sort.
// The recursive version leans on the call stack to remember which ranges
// still need sorting. Here an explicit stack of (low, high) pairs does the
// same job. After partitioning, the LARGER side is pushed first and the
// smaller one second, so the smaller side is always popped next; that
// keeps the stack at O(log n) entries even on bad pivots, which the plain
// recursive version can't promise (it can overflow the call stack).
// Average O(n log n), worst case O(n^2) time.
#include <stdio.h>

#define STACK_SIZE 64

/**
 * Swaps two ints.
 *
 * @param a first value
 * @param b second value
 */
void swap(int *a, int *b) {
  int t = *a;
  *a = *b;
  *b = t;
}

/**
 * Lomuto partition around arr[high].
 * Lomuto partition around the last element; returns the pivot's final index
 *
 * @param arr array being sorted
 * @param low first index of the range
 * @param high last index of the range (the pivot)
 * @return final index of the pivot
 */
int partition(int arr[], int low, int high) {
  int pivot = arr[high];
  int i = low - 1;
  for (int j = low; j < high; j++)
    if (arr[j] < pivot)
      swap(&arr[++i], &arr[j]);
  swap(&arr[i + 1], &arr[high]);
  return i + 1;
}

/**
 * Quick sort with an explicit stack of ranges (larger half pushed first, so
 * stack depth stays O(log n)). Average O(n log n).
 *
 * @param arr array to sort in place
 * @param size number of elements
 */
void iterativeQuickSort(int arr[], int size) {
  int stack[STACK_SIZE][2];
  int top = -1;

  stack[++top][0] = 0;
  stack[top][1] = size - 1;

  while (top >= 0) {
    int low = stack[top][0], high = stack[top][1];
    top--;
    if (low >= high)
      continue;

    int p = partition(arr, low, high);

    // left = [low, p-1], right = [p+1, high]; push the bigger one first
    if (p - low > high - p) {
      stack[++top][0] = low;
      stack[top][1] = p - 1;
      stack[++top][0] = p + 1;
      stack[top][1] = high;
    } else {
      stack[++top][0] = p + 1;
      stack[top][1] = high;
      stack[++top][0] = low;
      stack[top][1] = p - 1;
    }
  }
}

int main() {
  int arr[] = {10, 7, 8, 9, 1, 5, 3, 3, 12, 0};
  int size = sizeof(arr) / sizeof(arr[0]);

  printf("Before:");
  for (int i = 0; i < size; i++)
    printf(" %d", arr[i]);

  iterativeQuickSort(arr, size);

  printf("\nAfter: ");
  for (int i = 0; i < size; i++)
    printf(" %d", arr[i]);
  printf("\n");
  return 0;
}
