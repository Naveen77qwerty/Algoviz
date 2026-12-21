// Jump Search - on a sorted array, jump ahead in fixed-size blocks
// until landing on a block that could contain the target, then walk
// that block linearly. Sits between linear and binary search: block
// size sqrt(n) balances the number of jumps against the length of the
// final linear scan, giving O(sqrt n) time overall - worse than binary
// search's O(log n), but useful when jumping backward is expensive
// (e.g. searching on tape/disk instead of RAM).
#include <iostream>
#include <vector>
#include <cmath>
using namespace std;

int jumpSearch(vector<int> &arr, int target) {
  int size = (int)arr.size();
  int step = (int)sqrt(size);
  int prev = 0;

  // jump forward block by block while the target could still be ahead
  while (prev < size && arr[min(prev + step, size) - 1] < target) {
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
  vector<int> arr = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
  int target = 45;

  int result = jumpSearch(arr, target);

  if (result != -1) {
    cout << "Element found at index " << result << endl;
  } else {
    cout << "Element not found" << endl;
  }

  return 0;
}
