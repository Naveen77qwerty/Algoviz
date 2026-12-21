// Linear Search - walk the array from front to back, comparing each
// element to the target. Works on unsorted data and is the simplest
// search there is, but that generality costs you: O(n) time since in
// the worst case (target missing, or at the very end) every element
// gets checked.
#include <iostream>
#include <vector>
using namespace std;

int linearSearch(vector<int> &arr, int target) {
  for (int i = 0; i < (int)arr.size(); i++) {
    if (arr[i] == target) {
      return i;
    }
  }
  return -1;
}

int main() {
  vector<int> arr = {34, 7, 23, 32, 5, 62, 78, 41};
  int target = 5;

  int result = linearSearch(arr, target);

  if (result != -1) {
    cout << "Element found at index " << result << endl;
  } else {
    cout << "Element not found" << endl;
  }

  return 0;
}
