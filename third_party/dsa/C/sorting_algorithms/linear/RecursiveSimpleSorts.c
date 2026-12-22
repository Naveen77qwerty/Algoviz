// Recursive versions of Bubble, Insertion and Selection sort.
// The existing files use nested loops. The same algorithms can be written
// recursively, where each call handles one pass/element and recurses on
// the rest. Handy for seeing the loop invariant: after each call the
// sorted part of the array has grown by one.
// All three are still O(n^2) time, and use O(n) call-stack depth - so
// the loop versions are the better choice in practice.
#include <stdio.h>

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
 * Recursive bubble sort: one pass moves the largest of the first n elements
 * to the end. O(n^2).
 * one pass bubbles the largest of arr[0..n) to the end, then recurse on n-1
 *
 * @param arr array to sort in place
 * @param n number of leading elements still unsorted
 */
void bubbleSort(int arr[], int n) {
  if (n <= 1)
    return;
  int swapped = 0;
  for (int i = 0; i < n - 1; i++)
    if (arr[i] > arr[i + 1]) {
      swap(&arr[i], &arr[i + 1]);
      swapped = 1;
    }
  if (!swapped)
    return;  // already sorted, no need to recurse
  bubbleSort(arr, n - 1);
}

/**
 * Recursive insertion sort: sorts the first n-1 elements, then inserts the
 * last one. O(n^2).
 * sort the first n-1 elements, then insert arr[n-1] into its place
 *
 * @param arr array to sort in place
 * @param n number of leading elements to sort
 */
void insertionSort(int arr[], int n) {
  if (n <= 1)
    return;
  insertionSort(arr, n - 1);

  int last = arr[n - 1];
  int j = n - 2;
  while (j >= 0 && arr[j] > last) {
    arr[j + 1] = arr[j];
    j--;
  }
  arr[j + 1] = last;
}

/**
 * Recursive selection sort: puts the minimum of arr[start..] at start, then
 * recurses. O(n^2).
 * find the minimum of arr[start..], put it at start, recurse on the rest
 *
 * @param arr array to sort in place
 * @param start first unsorted index
 * @param n number of elements
 */
void selectionSort(int arr[], int start, int n) {
  if (start >= n - 1)
    return;
  int minIdx = start;
  for (int i = start + 1; i < n; i++)
    if (arr[i] < arr[minIdx])
      minIdx = i;
  swap(&arr[start], &arr[minIdx]);
  selectionSort(arr, start + 1, n);
}

/**
 * Prints a label followed by the array.
 *
 * @param label text printed first
 * @param arr array to print
 * @param n number of elements
 */
void print(const char *label, int arr[], int n) {
  printf("%s", label);
  for (int i = 0; i < n; i++)
    printf(" %d", arr[i]);
  printf("\n");
}

int main() {
  int a[] = {64, 34, 25, 12, 22, 11, 90};
  int b[] = {64, 34, 25, 12, 22, 11, 90};
  int c[] = {64, 34, 25, 12, 22, 11, 90};
  int n = 7;

  bubbleSort(a, n);
  insertionSort(b, n);
  selectionSort(c, 0, n);

  print("Recursive bubble:   ", a, n);
  print("Recursive insertion:", b, n);
  print("Recursive selection:", c, n);
  return 0;
}
