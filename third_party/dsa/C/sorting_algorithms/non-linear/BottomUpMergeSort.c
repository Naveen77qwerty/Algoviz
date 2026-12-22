// Bottom-Up (iterative) Merge Sort.
// The usual merge sort is top-down: split the array in half recursively
// until single elements remain, then merge on the way back up. This
// version skips the recursion entirely: treat every element as an already
// sorted run of width 1, merge neighbouring pairs into runs of 2, then 4,
// then 8... until one run covers the whole array.
// Same O(n log n) time, O(n) extra space, but no recursion stack and the
// merge passes are simple loops.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * Merges the sorted runs arr[left..mid) and arr[mid..right) (stable).
 * merge sorted arr[left..mid) and arr[mid..right) using tmp as scratch
 *
 * @param arr array holding both runs
 * @param tmp scratch space of at least right elements
 * @param left start of the first run
 * @param mid end of the first run / start of the second
 * @param right end of the second run (exclusive)
 */
void merge(int arr[], int tmp[], int left, int mid, int right) {
  int i = left, j = mid, k = left;
  while (i < mid && j < right)
    tmp[k++] = (arr[i] <= arr[j]) ? arr[i++] : arr[j++];  // <= keeps it stable
  while (i < mid)
    tmp[k++] = arr[i++];
  while (j < right)
    tmp[k++] = arr[j++];
  memcpy(arr + left, tmp + left, (right - left) * sizeof(int));
}

/**
 * Iterative merge sort: merges runs of width 1, 2, 4, ... Time O(n log n),
 * space O(n).
 *
 * @param arr array to sort in place
 * @param size number of elements
 */
void bottomUpMergeSort(int arr[], int size) {
  int *tmp = malloc(size * sizeof(int));

  for (int width = 1; width < size; width *= 2) {
    for (int left = 0; left < size - width; left += 2 * width) {
      int mid = left + width;
      int right = left + 2 * width;
      if (right > size)
        right = size;  // last run may be short
      merge(arr, tmp, left, mid, right);
    }
  }
  free(tmp);
}

int main() {
  int arr[] = {38, 27, 43, 3, 9, 82, 10, 55, 1, 64, 21};
  int size = sizeof(arr) / sizeof(arr[0]);

  printf("Before:");
  for (int i = 0; i < size; i++)
    printf(" %d", arr[i]);

  bottomUpMergeSort(arr, size);

  printf("\nAfter: ");
  for (int i = 0; i < size; i++)
    printf(" %d", arr[i]);
  printf("\n");
  return 0;
}
