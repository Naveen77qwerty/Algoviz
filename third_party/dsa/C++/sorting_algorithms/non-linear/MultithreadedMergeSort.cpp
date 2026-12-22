// Multithreaded Merge Sort (std::thread).
// Merge sort's two recursive halves are independent, so they can be
// sorted at the same time. Each call below hands its left half to a new
// thread and sorts the right half itself, then joins and merges. Spawning
// a thread per tiny sub-array would cost more than it saves, so below a
// depth limit it falls back to plain sequential sorting.
// Same O(n log n) work, but wall-clock time drops with more cores.
// Compile with: g++ -pthread MultithreadedMergeSort.cpp
#include <algorithm>
#include <iostream>
#include <thread>
#include <vector>
using namespace std;

const int MAX_DEPTH = 3;  // up to 2^3 = 8 concurrent leaf sorts

/**
 * Merges the sorted ranges arr[left..mid] and arr[mid+1..right] (stable).
 *
 * @param arr array holding both ranges
 * @param left start of the first range
 * @param mid end of the first range
 * @param right end of the second range
 */
void merge(vector<int> &arr, int left, int mid, int right) {
    // inplace_merge keeps the sort stable and does the temp-buffer work
    inplace_merge(arr.begin() + left, arr.begin() + mid + 1, arr.begin() + right + 1);
}

/**
 * Sorts a range, sorting the left half on a new thread while depth <
 * MAX_DEPTH, then merges.
 */
void mergeSort(vector<int> &arr, int left, int right, int depth) {
    if (left >= right)
        return;

    int mid = left + (right - left) / 2;

    if (depth < MAX_DEPTH) {
        thread leftThread(mergeSort, ref(arr), left, mid, depth + 1);
        mergeSort(arr, mid + 1, right, depth + 1);  // this thread does the other half itself
        leftThread.join();
    } else {
        mergeSort(arr, left, mid, depth + 1);
        mergeSort(arr, mid + 1, right, depth + 1);
    }

    merge(arr, left, mid, right);
}

int main() {
    vector<int> arr = {38, 27, 43, 3, 9, 82, 10, 55, 1, 64, 21, 7, 99, 14, 30, 5};

    cout << "Before:";
    for (int x : arr)
        cout << " " << x;

    mergeSort(arr, 0, arr.size() - 1, 0);

    cout << "\nAfter: ";
    for (int x : arr)
        cout << " " << x;
    cout << "\n";
    return 0;
}
