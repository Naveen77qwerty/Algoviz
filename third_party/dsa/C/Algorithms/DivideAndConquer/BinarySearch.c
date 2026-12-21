// Classic binary search, done recursively.
// Each call throws away half the remaining range, so it's O(log n)
// instead of the O(n) you'd get scanning linearly - only works because
// the array is sorted.
#include <stdio.h>

int binarySearch(int arr[], int low, int high, int target) {
  // range is empty, target just isn't in there
  if (low > high) {
    return -1;
  }

  // written this way (not (low+high)/2) to avoid overflow on huge low/high
  int mid = low + (high - low) / 2;

  if (arr[mid] == target) {
    return mid;
  } else if (arr[mid] > target) {
    return binarySearch(arr, low, mid - 1, target);  // go left
  } else {
    return binarySearch(arr, mid + 1, high, target);  // go right
  }
}

int main() {
  int arr[] = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
  int n = sizeof(arr) / sizeof(arr[0]);
  int target = 23;

  int result = binarySearch(arr, 0, n - 1, target);

  if (result != -1) {
    printf("Element found at index %d\n", result);
  } else {
    printf("Element not found\n");
  }

  return 0;
}
