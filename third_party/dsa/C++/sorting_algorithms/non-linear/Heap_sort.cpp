// Heap sort - build a max-heap out of the array, then repeatedly swap the
// root (the current maximum) with the last unsorted element and shrink the
// heap by one, restoring the heap property each time with sift-down. Since
// the max always sits at the root, moving it to the back grows a sorted
// suffix one element per iteration. O(n log n) in all cases, sorts in place
// with O(1) extra space - unlike merge sort - but isn't stable, since
// sift-down can reorder equal elements.
#include <iostream>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

// sift the element at root down until its subtree satisfies the max-heap
// property again - size marks how much of the array still counts as "in
// the heap" (the sorted suffix at the end is excluded)
void heapify(int arr[], int size, int root) {
    int largest = root;
    int left = 2 * root + 1;
    int right = 2 * root + 2;

    if (left < size && arr[left] > arr[largest])
        largest = left;
    if (right < size && arr[right] > arr[largest])
        largest = right;

    // a child beat the root - swap it up and keep sifting down from
    // wherever the root's value landed
    if (largest != root) {
        swap(arr[root], arr[largest]);
        heapify(arr, size, largest);
    }
}

void heap_sort(int arr[], int size) {
    // build the max-heap bottom-up, starting at the last non-leaf node
    // since leaves are already trivially valid one-element heaps
    for (int i = size / 2 - 1; i >= 0; i--)
        heapify(arr, size, i);

    // the root is always the largest remaining value - swap it to the end
    // and shrink the heap by one to grow a sorted suffix each round
    for (int end = size - 1; end > 0; end--) {
        swap(arr[0], arr[end]);
        heapify(arr, end, 0);
    }
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);

    heap_sort(arr, size);
    print(arr, size);
    return 0;
}
