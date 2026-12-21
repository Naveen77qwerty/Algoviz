// Counting sort - instead of comparing elements, count how many times each
// value occurs, turn those counts into prefix sums, then place each element
// straight into its final slot. No comparisons at all, so it sidesteps the
// O(n log n) comparison-sort lower bound: O(n + k) time where k is the range
// of input values, at the cost of O(k) extra space. Only worth it when k
// isn't much bigger than n - it's what radix sort uses as its per-digit
// subroutine.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

// handles negative values by shifting everything up by the minimum so
// counts can be indexed from 0 - the shift is undone on the way back out
void counting_sort(int arr[], int size) {
    int min = *min_element(arr, arr + size);
    int max = *max_element(arr, arr + size);
    int range = max - min + 1;

    vector<int> count(range, 0);
    vector<int> output(size);

    // tally how many times each value occurs
    for (int i = 0; i < size; i++)
        count[arr[i] - min]++;

    // turn counts into prefix sums, so count[v] becomes the last output
    // index (plus one) that value v's occurrences should land in
    for (int i = 1; i < range; i++)
        count[i] += count[i - 1];

    // walk backwards so equal values keep their original relative order,
    // which is what makes this sort stable
    for (int i = size - 1; i >= 0; i--) {
        int value = arr[i] - min;
        output[count[value] - 1] = arr[i];
        count[value]--;
    }

    for (int i = 0; i < size; i++)
        arr[i] = output[i];
}

int main() {
    int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
    int size = sizeof(arr) / sizeof(arr[0]);

    counting_sort(arr, size);
    print(arr, size);
    return 0;
}
