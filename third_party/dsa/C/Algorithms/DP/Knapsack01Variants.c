// 0/1 Knapsack - other ways to solve it (the existing Knapsack01.c is
// the 2D bottom-up table).
//   top-down      : recursion with memo[i][w] = best value using items
//                   i..n-1 with capacity w. Skips states never reached.
//   1D space-opt  : row i of the table only depends on row i-1, so one
//                   array is enough - as long as capacity is looped from
//                   high to low, so an item isn't counted twice.
// Both O(n * capacity); the 1D one needs O(capacity) memory.
#include <stdio.h>

#define MAX_N 50
#define MAX_W 500

int memo[MAX_N + 1][MAX_W + 1];

/**
 * Larger of two ints.
 *
 * @param a first value
 * @param b second value
 * @return the maximum of a and b
 */
int max(int a, int b) { return a > b ? a : b; }

/**
 * Best total value for the 0/1 knapsack, via memoised recursion over (item,
 * remaining capacity). Time O(n * capacity).
 *
 * @param wt item weights
 * @param val item values
 * @param n number of items
 * @param i index of the item being decided
 * @param w capacity still free
 * @return best value achievable from items i.. with w capacity left
 */
// Items with negative weights are skipped.
int topDown(int wt[], int val[], int n, int i, int w) {
  if (n < 0 || n > MAX_N || i < 0 || i > n || w < 0 || w > MAX_W) {
    printf("Knapsack dimensions out of range\n");
    return -1;
  }
  if (i == n)  // not w == 0 too: an item that weighs nothing still fits
    return 0;
  if (memo[i][w] != -1)
    return memo[i][w];

  int best = topDown(wt, val, n, i + 1, w);  // skip item i
  if (wt[i] >= 0 && wt[i] <= w)                            // or take it
    best = max(best, val[i] + topDown(wt, val, n, i + 1, w - wt[i]));
  return memo[i][w] = best;
}

/**
 * Best total value for the 0/1 knapsack using a single 1D table. Time O(n *
 * capacity), space O(capacity).
 *
 * @param wt item weights
 * @param val item values
 * @param n number of items
 * @param capacity knapsack capacity
 * @return best total value that fits in the knapsack
 */
int spaceOptimized(int wt[], int val[], int n, int capacity) {
  if (n < 0 || n > MAX_N || capacity < 0 || capacity > MAX_W) {
    printf("Knapsack dimensions out of range\n");
    return -1;
  }
  int dp[MAX_W + 1] = {0};
  for (int i = 0; i < n; i++)
    for (int w = capacity; wt[i] >= 0 && w >= wt[i]; w--)  // descending: dp[w - wt[i]] is still last row's
      dp[w] = max(dp[w], dp[w - wt[i]] + val[i]);
  return dp[capacity];
}

int main() {
  int wt[] = {1, 3, 4, 5};
  int val[] = {1, 4, 5, 7};
  int n = 4, capacity = 7;

  for (int i = 0; i <= MAX_N; i++)
    for (int w = 0; w <= MAX_W; w++)
      memo[i][w] = -1;

  printf("Top-down best value:      %d\n", topDown(wt, val, n, 0, capacity));
  printf("1D space-optimized value: %d\n", spaceOptimized(wt, val, n, capacity));
  return 0;
}
