// Order-Agnostic Binary Search.
// Works when you don't know whether the array is sorted ascending or
// descending. Compare the first and last elements to find the direction,
// then run ordinary binary search, flipping which half gets discarded when
// the array is descending. O(log n) time, O(1) space.
#include <iostream>
#include <vector>
using namespace std;

/**
 * Binary search that first detects whether the array is ascending or
 * descending. O(log n).
 *
 * @param arr sorted array (either direction)
 * @param target value to find
 * @return index of target, or -1 if absent
 */
int orderAgnosticSearch(const vector<int> &arr, int target) {
    int low = 0;
    int high = (int)arr.size() - 1;
    if (high < 0)
        return -1;
    // a single-element array has no direction; treat it as ascending
    bool ascending = arr[low] <= arr[high];

    while (low <= high) {
        int mid = low + (high - low) / 2;

        if (arr[mid] == target)
            return mid;

        if (ascending) {
            if (target < arr[mid])
                high = mid - 1;
            else
                low = mid + 1;
        } else {
            if (target < arr[mid])
                low = mid + 1;  // descending: smaller values are on the right
            else
                high = mid - 1;
        }
    }
    return -1;
}

int main() {
    vector<int> asc = {2, 5, 8, 12, 16, 23, 38, 56, 72, 91};
    vector<int> desc = {91, 72, 56, 38, 23, 16, 12, 8, 5, 2};

    cout << "Ascending, 23 -> index " << orderAgnosticSearch(asc, 23) << "\n";
    cout << "Descending, 23 -> index " << orderAgnosticSearch(desc, 23) << "\n";
    cout << "Descending, 50 -> index " << orderAgnosticSearch(desc, 50) << "\n";
    return 0;
}
