// Iterative Quick Sort.
// The recursive version leans on the call stack to remember which ranges
// still need sorting. Here an explicit stack of (low, high) pairs does the
// same job. After partitioning, the LARGER side is pushed first and the
// smaller one second, so the smaller side is always popped next; that
// keeps the stack at O(log n) entries even on bad pivots, which the plain
// recursive version can't promise (it can overflow the call stack).
// Average O(n log n), worst case O(n^2) time.
#include <iostream>
#include <stack>
#include <utility>
#include <vector>
using namespace std;

/**
 * Lomuto partition around arr[high].
 * Lomuto partition around the last element; returns the pivot's final index
 *
 * @param arr array being sorted
 * @param low first index of the range
 * @param high last index of the range (the pivot)
 * @return final index of the pivot
 */
int partition(vector<int> &arr, int low, int high) {
    int pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++)
        if (arr[j] < pivot)
            swap(arr[++i], arr[j]);
    swap(arr[i + 1], arr[high]);
    return i + 1;
}

/**
 * Quick sort with an explicit stack of ranges (larger half pushed first, so
 * stack depth stays O(log n)). Average O(n log n).
 *
 * @param arr array to sort in place
 */
void iterativeQuickSort(vector<int> &arr) {
    stack<pair<int, int>> ranges;
    ranges.push({0, (int)arr.size() - 1});

    while (!ranges.empty()) {
        auto [low, high] = ranges.top();
        ranges.pop();
        if (low >= high)
            continue;

        int p = partition(arr, low, high);

        // left = [low, p-1], right = [p+1, high]; push the bigger one first
        if (p - low > high - p) {
            ranges.push({low, p - 1});
            ranges.push({p + 1, high});
        } else {
            ranges.push({p + 1, high});
            ranges.push({low, p - 1});
        }
    }
}

int main() {
    vector<int> arr = {10, 7, 8, 9, 1, 5, 3, 3, 12, 0};

    cout << "Before:";
    for (int x : arr)
        cout << " " << x;

    iterativeQuickSort(arr);

    cout << "\nAfter: ";
    for (int x : arr)
        cout << " " << x;
    cout << "\n";
    return 0;
}
