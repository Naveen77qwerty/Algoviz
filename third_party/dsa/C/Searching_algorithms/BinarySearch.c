// Binary Search - on a sorted array, repeatedly compare the target to
// the middle element and throw away the half of the range that can't
// contain it. Each step cuts the search space in half, giving O(log n)
// time instead of the O(n) a linear scan would need. Iterative here to
// avoid the extra call-stack overhead of the recursive version.
#include <stdio.h>

int binarySearch(int arr[], int size, int target) {
  int low = 0;
  int high = size - 1;

  while (low <= high) {
    // written this way (not (low+high)/2) to avoid overflow on huge low/high
    int mid = low + (high - low) / 2;

    if (arr[mid] == target) {
      return mid;
    } else if (arr[mid] < target) {
      low = mid + 1;  // target is in the right half
    } else {
      high = mid - 1;  // target is in the left half
    }
  }

  return -1;
}

int main() {
  int arr[] = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
  int size = sizeof(arr) / sizeof(arr[0]);
  int target = 56;

  int result = binarySearch(arr, size, target);

  if (result != -1) {
    printf("Element found at index %d\n", result);
  } else {
    printf("Element not found\n");
  }

  return 0;
}
