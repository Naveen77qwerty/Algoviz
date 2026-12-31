// Kadane's algorithm - maximum sum of a contiguous subarray, O(n)
// single pass. The trick: at each position decide whether extending
// the running subarray is still worth it, or whether it's dragged
// down so much by negatives that starting fresh from here beats it.
#include <stdio.h>

int kadane(int arr[], int n) {
  if (n <= 0)
    return 0;

  int maxSum = arr[0];
  int currSum = arr[0];  // best sum of a subarray ending exactly at i

  for (int i = 1; i < n; i++) {
    // if the running sum plus this element beats the element alone,
    // keep extending; otherwise the running sum is a liability and
    // we're better off starting a brand new subarray at i
    currSum = currSum + arr[i] > arr[i] ? currSum + arr[i] : arr[i];
    maxSum = currSum > maxSum ? currSum : maxSum;
  }

  return maxSum;
}

int main() {
  int arr[] = {-2, 1, -3, 4, -1, 2, 1, -5, 4};
  int n = sizeof(arr) / sizeof(arr[0]);

  printf("Maximum subarray sum: %d\n", kadane(arr, n));
  return 0;
}
