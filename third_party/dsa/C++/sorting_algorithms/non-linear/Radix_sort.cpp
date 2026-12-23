// Radix sort - instead of comparing whole numbers, sort digit by digit
// from least to most significant, using a stable counting sort as the
// subroutine at each digit. Doing the least-significant digit first is
// what makes this work: each pass refines the ordering from the previous
// one without undoing it. O(d * (n + k)) where d is the digit count and
// k is the base (10 here), so effectively linear for fixed-width numbers.
#include <iostream>
#include <vector>
using namespace std;

void print(int arr[], int size) {
    for (int i = 0; i < size; i++)
        cout << arr[i] << " ";
    cout << endl;
}

// need the max value just to know how many digits we have to sort by
int get_max(int arr[], int size) {
    int max = arr[0];
    for (int i = 1; i < size; i++)
        if (arr[i] > max)
            max = arr[i];
    return max;
}

// counting sort keyed on one digit, picked out by (value / exp) % 10 -
// exp = 1 grabs the ones digit, exp = 10 the tens digit, and so on
void counting_sort_by_digit(int arr[], int size, int exp) {
    vector<int> output(size);  // an array's size has to be known when compiling in C++
    int count[10] = {0};

    // tally how many values have each digit 0-9
    for (int i = 0; i < size; i++)
        count[(arr[i] / exp) % 10]++;

    // turn counts into prefix sums, so count[d] becomes the number of
    // elements with a digit <= d - i.e. each element's final index bound
    for (int i = 1; i < 10; i++)
        count[i] += count[i - 1];

    // walk backwards so equal digits keep their original relative order,
    // which is what makes each pass (and radix sort overall) stable
    for (int i = size - 1; i >= 0; i--) {
        int digit = (arr[i] / exp) % 10;
        output[count[digit] - 1] = arr[i];
        count[digit]--;
    }

    for (int i = 0; i < size; i++)
        arr[i] = output[i];
}

void radix_sort(int arr[], int size) {
    int max = get_max(arr, size);

    // one counting-sort pass per digit, stopping once exp has climbed
    // past the highest digit in the largest number
    for (int exp = 1; max / exp > 0; exp *= 10)
        counting_sort_by_digit(arr, size, exp);
}

int main() {
    int arr[] = {170, 45, 75, 90, 802, 24, 2, 66};
    int size = sizeof(arr) / sizeof(arr[0]);

    radix_sort(arr, size);
    print(arr, size);
    return 0;
}
