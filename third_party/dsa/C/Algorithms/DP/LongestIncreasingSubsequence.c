// Longest Increasing Subsequence - the O(n^2) DP version (there's an
// O(n log n) approach with binary search, but this is the simpler one
// to reason about). dp[i] = length of the longest increasing run that
// ends exactly at index i.
#include <stdio.h>

int longestIncreasingSubsequence(int arr[], int n) {
  if (n <= 0)
    return 0;

  int dp[n];
  for (int i = 0; i < n; i++)
    dp[i] = 1;  // every element is at least a subsequence of length 1 on its own

  int maxLen = 1;

  for (int i = 1; i < n; i++) {
    // look back at every earlier element - if it's smaller, we could
    // extend its subsequence by putting arr[i] on the end
    for (int j = 0; j < i; j++) {
      if (arr[j] < arr[i] && dp[j] + 1 > dp[i])
        dp[i] = dp[j] + 1;
    }
    if (dp[i] > maxLen)
      maxLen = dp[i];
  }

  return maxLen;
}

int main() {
  int arr[] = {10, 9, 2, 5, 3, 7, 101, 18};
  int n = sizeof(arr) / sizeof(arr[0]);

  printf("Length of LIS: %d\n", longestIncreasingSubsequence(arr, n));
  return 0;
}
