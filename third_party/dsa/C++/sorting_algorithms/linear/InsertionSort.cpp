// Insertion sort - builds up a sorted prefix one element at a time, like
// sorting a hand of playing cards: pull the next card out and slide it
// into place among the ones you've already sorted. O(n^2) worst case but
// close to O(n) on nearly-sorted input, and stable.
#include <iostream>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

void insertion_sort(int arr[], int size) {
    // arr[0..i-1] is always sorted going into each iteration; we just
    // need to find where arr[i] belongs in it
    for (int i = 1; i < size; i++) {
        int key = arr[i];
        int j = i - 1;
        // shift everything bigger than key one slot right to open up
        // a gap, instead of doing a bunch of pairwise swaps
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);
    insertion_sort(arr, size);
    print(arr, size);
    return 0;
}
