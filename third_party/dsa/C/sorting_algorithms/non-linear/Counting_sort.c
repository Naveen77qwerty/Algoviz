// Counting Sort - instead of comparing elements, count how many times each
// value occurs, turn those counts into prefix sums, then place each element
// straight into its final slot. No comparisons at all, so it sidesteps the
// O(n log n) comparison-sort lower bound: O(n + k) time where k is the range
// of input values, at the cost of O(k) extra space. Only worth it when k
// isn't much bigger than n - it's what radix sort uses as its per-digit
// subroutine.
#include <stdio.h>
#include <stdlib.h>

void print(int arr[], int size) {
  for (int i = 0; i < size; i++) {
    printf("%d ", arr[i]);
  }
  printf("\n");
}

// need the max (and min, below) to size the count array to the exact
// value range and to know how far to shift indices
int get_max(int arr[], int size) {
  int max = arr[0];
  for (int i = 1; i < size; i++) {
    if (arr[i] > max)
      max = arr[i];
  }
  return max;
}

int get_min(int arr[], int size) {
  int min = arr[0];
  for (int i = 1; i < size; i++) {
    if (arr[i] < min)
      min = arr[i];
  }
  return min;
}

// handles negative values by shifting everything up by min so counts can
// be indexed from 0 - the shift is undone when values are written back out
void counting_sort(int arr[], int size) {
  int min = get_min(arr, size);
  int max = get_max(arr, size);
  int range = max - min + 1;

  int *count = (int *)calloc(range, sizeof(int));
  int *output = (int *)malloc(size * sizeof(int));

  // tally how many times each value occurs
  for (int i = 0; i < size; i++)
    count[arr[i] - min]++;

  // turn counts into prefix sums so count[v] tells us the last output
  // index (plus one) that value v's occurrences should land in
  for (int i = 1; i < range; i++)
    count[i] += count[i - 1];

  // walk backwards through the input so equal values keep their original
  // relative order in output - that's what makes this sort stable
  for (int i = size - 1; i >= 0; i--) {
    int value = arr[i] - min;
    output[count[value] - 1] = arr[i];
    count[value]--;
  }

  for (int i = 0; i < size; i++)
    arr[i] = output[i];

  free(count);
  free(output);
}

int main() {
  int arr[] = {12, 87, 54, 21, 58, 45, 32, 90, 11, 67};
  int size = sizeof(arr) / sizeof(arr[0]);

  counting_sort(arr, size);
  print(arr, size);
  return 0;
}
