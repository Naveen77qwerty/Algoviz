// Bucket Sort - scatter values into buckets based on roughly where they'd
// land in a sorted [0, 1) range, sort each bucket separately, then just
// walk the buckets in order and concatenate. Works great when the input
// is uniformly distributed over a known range; if everything piles into
// one bucket you're basically back to plain insertion sort. Average
// case O(n + k), worst case O(n^2) if the distribution is bad.
#include <stdio.h>

void print(float arr[], int size) {
  for (int i = 0; i < size; i++) {
    printf("%.4f ", arr[i]);
  }
  printf("\n");
}

// small buckets are already nearly sorted, so plain insertion sort is
// cheap enough here instead of pulling in something fancier
void insertion_sort(float arr[], int size) {
  for (int i = 1; i < size; i++) {
    float key = arr[i];
    int j = i - 1;
    while (j >= 0 && arr[j] > key) {
      arr[j + 1] = arr[j];
      j--;
    }
    arr[j + 1] = key;
  }
}

void bucket_sort(float arr[], int size) {
  // one bucket per element is overkill but keeps the math simple: with
  // values in [0, 1), size buckets gives good spread for typical input
  float buckets[size][size];
  int bucket_count[size];

  for (int i = 0; i < size; i++)
    bucket_count[i] = 0;

  for (int i = 0; i < size; i++) {
    // scale the [0,1) value up into a bucket index; clamp in case
    // something is exactly 1.0 or floating point rounds it up there
    int index = (int)(arr[i] * size);
    if (index >= size)
      index = size - 1;
    buckets[index][bucket_count[index]++] = arr[i];
  }

  // buckets are already in order relative to each other, so sorting
  // within each one and reading them back in order sorts everything
  int k = 0;
  for (int i = 0; i < size; i++) {
    insertion_sort(buckets[i], bucket_count[i]);
    for (int j = 0; j < bucket_count[i]; j++)
      arr[k++] = buckets[i][j];
  }
}

int main() {
  float arr[] = {0.897, 0.565, 0.656, 0.1234, 0.665, 0.3434};
  int size = sizeof(arr) / sizeof(arr[0]);

  bucket_sort(arr, size);
  print(arr, size);
  return 0;
}
