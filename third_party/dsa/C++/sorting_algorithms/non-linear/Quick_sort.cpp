// Quick sort - pick a pivot, partition the array so smaller elements end
// up left of it and larger ones right, then recurse on each side. Average
// O(n log n), but a bad pivot choice (already-sorted input with a
// last-element pivot, like here) degrades to O(n^2). Sorts in place, not
// stable.
#include <iostream>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

// Lomuto partition: pivot is the last element, i tracks the boundary of
// the "confirmed smaller than pivot" region as j scans across. Once j
// finishes, everything from start..i is < pivot, so swapping the pivot
// into i+1 drops it exactly where it belongs.
int partition(int arr[], int start, int end) {
    int pivot = arr[end];
    int i = start - 1;
    for (int j = start; j < end; j++) {
        if (arr[j] < pivot) {
            i++;
            swap(arr[i], arr[j]);
        }
    }
    i++;
    swap(arr[i], arr[end]);
    return i;
}

void quick_sort(int arr[], int start, int end) {
    // base case: zero or one element, already sorted by definition
    if (start >= end)
        return;
    int pivot = partition(arr, start, end);
    // pivot's final position is locked in, so recurse only on the two
    // sides around it
    quick_sort(arr, start, pivot - 1);
    quick_sort(arr, pivot + 1, end);
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);
    quick_sort(arr, 0, size - 1);
    print(arr, size);
    return 0;
}
