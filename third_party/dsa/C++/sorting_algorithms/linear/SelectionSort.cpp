// Selection sort - for each position, scan the rest of the array for the
// smallest remaining value and drop it there. O(n^2) always, no matter how
// sorted the input already is, but it only does O(n) swaps total (unlike
// bubble sort), which matters if writes are expensive. Not stable.
#include <iostream>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

void selection_sort(int arr[], int size) {
    for (int i = 0; i < size; i++) {
        int min_index = i;
        // find the smallest value in the unsorted tail arr[i..size-1]
        for (int j = i + 1; j < size; j++)
            if (arr[j] < arr[min_index])
                min_index = j;
        // one swap per outer iteration is all this algorithm needs
        swap(arr[i], arr[min_index]);
    }
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);
    selection_sort(arr, size);
    print(arr, size);
    return 0;
}
