// Subset Sum - other ways to solve it (the existing SubsetSum.c is the
// 2D bottom-up table).
//   top-down     : memo[i][s] = can items i..n-1 make sum s?
//   1D space-opt : dp[s] = "sum s is reachable". Loop s from high to low
//                  so each item is used at most once. O(target) memory.
// Both O(n * target).
#include <stdio.h>

#define MAX_N 50
#define MAX_S 500

int memo[MAX_N + 1][MAX_S + 1];  // -1 unknown, 0 false, 1 true

/**
 * Can some subset of arr[i..] add up to sum? Memoised recursion. Time O(n *
 * sum).
 *
 * @param arr input numbers
 * @param n number of elements
 * @param i index of the element being decided
 * @param sum amount still to reach
 * @return true if the remaining sum can be reached
 */
// Negative set numbers are skipped. A sum below 0 can't be reached, so it returns 0 (the
// recursion relies on that when a number overshoots); spaceOptimized() refuses one with -1.
int topDown(int arr[], int n, int i, int sum) {
  if (n < 0 || n > MAX_N || i < 0 || i > n || sum > MAX_S) {
    printf("Subset sum dimensions out of range\n");
    return -1;
  }
  if (sum == 0)
    return 1;
  if (i == n || sum < 0)
    return 0;
  if (memo[i][sum] != -1)
    return memo[i][sum];

  int result = (arr[i] >= 0 && topDown(arr, n, i + 1, sum - arr[i])) ||  // take
               topDown(arr, n, i + 1, sum);             // skip
  return memo[i][sum] = result;
}

/**
 * Can some subset of arr add up to target? Uses a single 1D reachability
 * table. Time O(n * target), space O(target).
 *
 * @param arr input numbers
 * @param n number of elements
 * @param target sum to reach
 * @return true if a subset sums to target
 */
int spaceOptimized(int arr[], int n, int target) {
  if (n < 0 || n > MAX_N || target < 0 || target > MAX_S) {
    printf("Subset sum dimensions out of range\n");
    return -1;
  }
  int dp[MAX_S + 1] = {0};
  dp[0] = 1;  // empty subset makes 0
  for (int i = 0; i < n; i++)
    for (int s = target; arr[i] >= 0 && s >= arr[i]; s--)
      if (dp[s - arr[i]])
        dp[s] = 1;
  return dp[target];
}

int main() {
  int arr[] = {3, 34, 4, 12, 5, 2};
  int n = sizeof(arr) / sizeof(arr[0]);
  int targets[] = {9, 30, 13};

  for (int t = 0; t < 3; t++) {
    for (int i = 0; i <= MAX_N; i++)
      for (int s = 0; s <= MAX_S; s++)
        memo[i][s] = -1;
    printf("Target %2d -> top-down: %s, 1D: %s\n", targets[t],
           topDown(arr, n, 0, targets[t]) ? "yes" : "no",
           spaceOptimized(arr, n, targets[t]) ? "yes" : "no");
  }
  return 0;
}
