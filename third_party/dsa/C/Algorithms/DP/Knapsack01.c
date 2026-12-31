// 0/1 Knapsack - classic DP, each item is either taken whole or not at
// all (no fractional picks, that'd be the greedy version). dp[i][w] is
// the best value using the first i items with capacity w. O(n * capacity).
#include <stdio.h>

int max(int a, int b) {
  return a > b ? a : b;
}

// Items with negative weights are skipped.
int knapsack01(int weights[], int values[], int n, int capacity) {
  int dp[n + 1][capacity + 1];

  for (int i = 0; i <= n; i++) {
    for (int w = 0; w <= capacity; w++) {
      if (i == 0) {
        dp[i][w] = 0;  // no items, so no value; no room is not zero when an item weighs nothing
      } else if (weights[i - 1] >= 0 && weights[i - 1] <= w) {
        // item i fits: either take it (add its value, use remaining
        // capacity from the rest) or skip it - keep whichever is better
        dp[i][w] = max(values[i - 1] + dp[i - 1][w - weights[i - 1]], dp[i - 1][w]);
      } else {
        dp[i][w] = dp[i - 1][w];  // doesn't fit, so skipping is forced
      }
    }
  }

  return dp[n][capacity];
}

int main() {
  int weights[] = {1, 3, 4, 5};
  int values[] = {1, 4, 5, 7};
  int n = sizeof(weights) / sizeof(weights[0]);
  int capacity = 7;

  printf("Maximum value: %d\n", knapsack01(weights, values, n, capacity));
  return 0;
}
