// Jump Search - on a sorted array, jump ahead in fixed-size blocks
// until landing on a block that could contain the target, then walk
// that block linearly. Sits between linear and binary search: block
// size sqrt(n) balances the number of jumps against the length of the
// final linear scan, giving O(sqrt n) time overall - worse than binary
// search's O(log n), but useful when jumping backward is expensive
// (e.g. searching on tape/disk instead of RAM).
#include <stdio.h>
#include <math.h>

int jumpSearch(int arr[], int size, int target) {
  int step = (int)sqrt(size);
  int prev = 0;

  // jump forward block by block while the target could still be ahead
  while (prev < size && arr[(prev + step < size ? prev + step : size) - 1] < target) {
    prev += step;
    if (prev >= size) {
      return -1;
    }
  }

  // linear scan within the block that might hold the target
  for (int i = prev; i < prev + step && i < size; i++) {
    if (arr[i] == target) {
      return i;
    }
    if (arr[i] > target) {
      break;
    }
  }

  return -1;
}

int main() {
  int arr[] = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
  int size = sizeof(arr) / sizeof(arr[0]);
  int target = 45;

  int result = jumpSearch(arr, size, target);

  if (result != -1) {
    printf("Element found at index %d\n", result);
  } else {
    printf("Element not found\n");
  }

  return 0;
}
