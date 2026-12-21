// Linear Search - walk the array from front to back, comparing each
// element to the target. Works on unsorted data and is the simplest
// search there is, but that generality costs you: O(n) time since in
// the worst case (target missing, or at the very end) every element
// gets checked.
#include <stdio.h>

int linearSearch(int arr[], int size, int target) {
  for (int i = 0; i < size; i++) {
    if (arr[i] == target) {
      return i;
    }
  }
  return -1;
}

int main() {
  int arr[] = {34, 7, 23, 32, 5, 62, 78, 41};
  int size = sizeof(arr) / sizeof(arr[0]);
  int target = 5;

  int result = linearSearch(arr, size, target);

  if (result != -1) {
    printf("Element found at index %d\n", result);
  } else {
    printf("Element not found\n");
  }

  return 0;
}
