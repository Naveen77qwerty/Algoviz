// Binary Search - on a sorted array, repeatedly compare the target to
// the middle element and throw away the half of the range that can't
// contain it. Each step cuts the search space in half, giving O(log n)
// time instead of the O(n) a linear scan would need. Iterative here to
// avoid the extra call-stack overhead of the recursive version.
#include <iostream>
#include <vector>
using namespace std;

int binarySearch(vector<int> &arr, int target) {
  int low = 0;
  int high = (int)arr.size() - 1;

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
  vector<int> arr = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
  int target = 56;

  int result = binarySearch(arr, target);

  if (result != -1) {
    cout << "Element found at index " << result << endl;
  } else {
    cout << "Element not found" << endl;
  }

  return 0;
}
