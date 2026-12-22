// Longest Increasing Subsequence - other ways to solve it (the existing
// LongestIncreasingSubsequence.c is the O(n^2) bottom-up table).
//   top-down      : memo[i] = LIS length that ENDS at index i, found by
//                   recursing on every earlier smaller element. O(n^2).
//   patience sort : keep tails[k] = smallest possible last value of an
//                   increasing subsequence of length k+1. tails stays
//                   sorted, so each element is placed with a binary
//                   search. O(n log n).
#include <stdio.h>

#define MAX_N 100

int memo[MAX_N];

/**
 * Length of the longest increasing subsequence that ends exactly at index i
 * (memoised).
 *
 * @param arr input sequence
 * @param i index the subsequence must end at
 * @return LIS length ending at arr[i]
 */
int endingAt(int arr[], int i) {
  if (memo[i] != -1)
    return memo[i];
  int best = 1;  // the element alone
  for (int j = 0; j < i; j++)
    if (arr[j] < arr[i]) {
      int len = endingAt(arr, j) + 1;
      if (len > best)
        best = len;
    }
  return memo[i] = best;
}

/**
 * LIS length via memoised recursion: best of endingAt(i) over all i. Time
 * O(n^2).
 *
 * @param arr input sequence
 * @param n number of elements
 * @return length of the longest strictly increasing subsequence
 */
int topDown(int arr[], int n) {
  for (int i = 0; i < n; i++)
    memo[i] = -1;
  int best = 0;
  for (int i = 0; i < n; i++) {
    int len = endingAt(arr, i);
    if (len > best)
      best = len;
  }
  return best;
}

/**
 * LIS length with the patience-sorting technique and binary search. Time O(n
 * log n), space O(n).
 *
 * @param arr input sequence
 * @param n number of elements
 * @return length of the longest strictly increasing subsequence
 */
int patience(int arr[], int n) {
  int tails[MAX_N], len = 0;
  for (int i = 0; i < n; i++) {
    // first tail >= arr[i]: replace it (or extend if none)
    int lo = 0, hi = len;
    while (lo < hi) {
      int mid = lo + (hi - lo) / 2;
      if (tails[mid] < arr[i])
        lo = mid + 1;
      else
        hi = mid;
    }
    tails[lo] = arr[i];
    if (lo == len)
      len++;
  }
  return len;
}

int main() {
  int arr[] = {10, 9, 2, 5, 3, 7, 101, 18};
  int n = sizeof(arr) / sizeof(arr[0]);

  printf("Top-down LIS length:  %d\n", topDown(arr, n));
  printf("Patience LIS length:  %d\n", patience(arr, n));
  return 0;
}
