// Bubble sort - repeatedly walks the array swapping adjacent out-of-order
// pairs, so the largest unsorted element "bubbles" to the end each pass.
// O(n^2) worst/average case, O(n) best case thanks to the early-exit
// below, and stable since equal elements are never swapped past each other.
#include <iostream>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

void bubble_sort(int arr[], int size) {
    // each full pass guarantees one more element at the tail is in its
    // final spot, so we shrink the unsorted window by one each time
    for (int i = 0; i < size - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < size - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                swap(arr[j], arr[j + 1]);
                swapped = true;
            }
        }
        // no swaps means the array is already sorted, no point grinding
        // through the remaining passes
        if (!swapped)
            break;
    }
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);
    bubble_sort(arr, size);
    print(arr, size);
    return 0;
}
