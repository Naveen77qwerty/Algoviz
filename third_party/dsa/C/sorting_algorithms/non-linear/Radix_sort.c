// Radix Sort (LSD, base 10) - sort integers digit by digit starting from
// the ones place, using a stable counting sort as the subroutine for
// each digit. Doing the least-significant digit first and keeping each
// pass stable is what makes the final pass (most significant digit)
// produce a fully sorted array. O(d * (n + k)) where d is the number of
// digits in the largest value and k is the digit base (10 here).
#include <stdio.h>

void print(int arr[], int size) {
  for (int i = 0; i < size; i++) {
    printf("%d ", arr[i]);
  }
  printf("\n");
}

// need the max value just to know how many digit passes we have to make
int get_max(int arr[], int size) {
  int max = arr[0];
  for (int i = 1; i < size; i++) {
    if (arr[i] > max)
      max = arr[i];
  }
  return max;
}

// counting sort on a single digit, picked out via (arr[i] / exp) % 10.
// exp = 1 grabs the ones digit, exp = 10 the tens digit, and so on.
// this has to be stable or the whole radix sort falls apart.
void counting_sort_by_digit(int arr[], int size, int exp) {
  int output[size];
  int count[10] = {0};

  // tally how many values fall into each digit bucket 0-9
  for (int i = 0; i < size; i++)
    count[(arr[i] / exp) % 10]++;

  // turn counts into prefix sums so count[d] tells us the last output
  // index (plus one) that digit d's values should land in
  for (int i = 1; i < 10; i++)
    count[i] += count[i - 1];

  // walk backwards through the input so equal digits keep their
  // original relative order in output - that's what keeps this stable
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

  // exp marches through 1, 10, 100, ... - one counting sort pass per
  // digit position, stopping once exp exceeds the largest number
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
