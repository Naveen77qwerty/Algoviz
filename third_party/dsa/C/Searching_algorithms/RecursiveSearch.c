// Recursive versions of Binary Search and Linear Search.
// The existing files are iterative loops. Recursion expresses the same
// idea as "solve a smaller version of the same problem":
//   binary : compare with the middle, then search only the half that can
//            hold the target. O(log n) time, O(log n) call-stack depth.
//   linear : check the first element, then search the rest.
//            O(n) time, O(n) call-stack depth.
// The iterative versions use O(1) extra space, so they win in practice.
#include <stdio.h>

/**
 * Recursive binary search on a sorted array. O(log n) time and stack depth.
 *
 * @param arr array sorted ascending
 * @param low first index still in range
 * @param high last index still in range
 * @param target value to find
 * @return index of target, or -1 if absent
 */
int binarySearch(int arr[], int low, int high, int target) {
  if (low > high)
    return -1;  // empty range: not here

  int mid = low + (high - low) / 2;
  if (arr[mid] == target)
    return mid;
  if (arr[mid] < target)
    return binarySearch(arr, mid + 1, high, target);
  return binarySearch(arr, low, mid - 1, target);
}

/**
 * Recursive linear search. O(n) time and stack depth.
 *
 * @param arr array to scan
 * @param index current position
 * @param size number of elements
 * @param target value to find
 * @return index of the first match, or -1 if absent
 */
int linearSearch(int arr[], int index, int size, int target) {
  if (index == size)
    return -1;
  if (arr[index] == target)
    return index;
  return linearSearch(arr, index + 1, size, target);
}

int main() {
  int arr[] = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
  int size = sizeof(arr) / sizeof(arr[0]);

  printf("Recursive binary search for 56: index %d\n", binarySearch(arr, 0, size - 1, 56));
  printf("Recursive binary search for 7:  index %d\n", binarySearch(arr, 0, size - 1, 7));
  printf("Recursive linear search for 23: index %d\n", linearSearch(arr, 0, size, 23));
  printf("Recursive linear search for 7:  index %d\n", linearSearch(arr, 0, size, 7));
  return 0;
}
