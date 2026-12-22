// Recursive versions of Binary Search and Linear Search.
// The existing files are iterative loops. Recursion expresses the same
// idea as "solve a smaller version of the same problem":
//   binary : compare with the middle, then search only the half that can
//            hold the target. O(log n) time, O(log n) call-stack depth.
//   linear : check the first element, then search the rest.
//            O(n) time, O(n) call-stack depth.
// The iterative versions use O(1) extra space, so they win in practice.
#include <iostream>
#include <vector>
using namespace std;

/**
 * Recursive binary search on a sorted array. O(log n) time and stack depth.
 *
 * @param arr array sorted ascending
 * @param low first index still in range
 * @param high last index still in range
 * @param target value to find
 * @return index of target, or -1 if absent
 */
int binarySearch(const vector<int> &arr, int low, int high, int target) {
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
 * @param target value to find
 * @return index of the first match, or -1 if absent
 */
int linearSearch(const vector<int> &arr, size_t index, int target) {
    if (index == arr.size())
        return -1;
    if (arr[index] == target)
        return index;
    return linearSearch(arr, index + 1, target);
}

int main() {
    vector<int> arr = {2, 5, 8, 12, 16, 23, 38, 45, 56, 72, 91};
    int high = arr.size() - 1;

    cout << "Recursive binary search for 56: index " << binarySearch(arr, 0, high, 56) << "\n";
    cout << "Recursive binary search for 7:  index " << binarySearch(arr, 0, high, 7) << "\n";
    cout << "Recursive linear search for 23: index " << linearSearch(arr, 0, 23) << "\n";
    cout << "Recursive linear search for 7:  index " << linearSearch(arr, 0, 7) << "\n";
    return 0;
}
