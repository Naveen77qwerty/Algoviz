// Merge sort - classic divide and conquer: split in half, recursively
// sort each half, then merge the two sorted halves back together.
// Guaranteed O(n log n) regardless of input order, at the cost of O(n)
// extra space for the merge buffers. Stable, since the <= below favors
// the left half on ties.
#include <iostream>
#include <vector>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

// merges two already-sorted halves into arr - always takes the smaller
// of the two front elements; using <= instead of < keeps left-half
// elements ahead of equal right-half ones, which is what stability needs
void merger(int left[], int leftsize, int right[], int rightsize, int arr[]) {
    int i = 0, j = 0, k = 0;
    while (i < leftsize && j < rightsize)
        arr[k++] = (left[i] <= right[j]) ? left[i++] : right[j++];
    // whichever half still has leftovers is already sorted, so just copy it over
    while (i < leftsize)
        arr[k++] = left[i++];
    while (j < rightsize)
        arr[k++] = right[j++];
}

void merge_sort(int arr[], int size) {
    // base case: a single element is trivially sorted
    if (size <= 1)
        return;

    int mid = size / 2;
    // vectors, not arrays: an array's size has to be known when compiling in C++
    vector<int> left(mid), right(size - mid);

    for (int i = 0; i < mid; i++)
        left[i] = arr[i];
    for (int i = mid; i < size; i++)
        right[i - mid] = arr[i];

    // sort each half on its own, then combine - recursion bottoms out
    // once halves shrink down to single elements
    merge_sort(left.data(), mid);
    merge_sort(right.data(), size - mid);
    merger(left.data(), mid, right.data(), size - mid, arr);
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);

    merge_sort(arr, size);
    print(arr, size);
    return 0;
}
