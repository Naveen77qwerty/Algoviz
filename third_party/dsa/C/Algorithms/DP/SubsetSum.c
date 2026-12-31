// Subset Sum - does any subset of the array add up to exactly "sum"?
// dp[i][j] = true if some subset of the first i elements sums to j.
// Basically the yes/no cousin of the 0/1 knapsack table. O(n * sum).
#include <stdio.h>
#include <stdbool.h>

// Negative set numbers are skipped.
bool subsetSum(int set[], int n, int sum) {
  bool dp[n + 1][sum + 1];

  // sum 0 is always achievable - just pick the empty subset
  for (int i = 0; i <= n; i++) {
    dp[i][0] = true;
  }

  // with zero elements to pick from, nothing but sum 0 is reachable
  for (int j = 1; j <= sum; j++) {
    dp[0][j] = false;
  }

  for (int i = 1; i <= n; i++) {
    for (int j = 1; j <= sum; j++) {
      if (set[i - 1] < 0 || set[i - 1] > j) {
        dp[i][j] = dp[i - 1][j];  // element's too big to use, so it can't help here
      } else {
        // either this element is skipped, or it's used and we need the
        // rest to make up the remainder
        dp[i][j] = dp[i - 1][j] || dp[i - 1][j - set[i - 1]];
      }
    }
  }

  return dp[n][sum];
}

int main() {
  int set[] = {3, 34, 4, 12, 5, 2};
  int n = sizeof(set) / sizeof(set[0]);
  int sum = 9;

  if (subsetSum(set, n, sum)) {
    printf("A subset with sum %d exists\n", sum);
  } else {
    printf("No subset with sum %d exists\n", sum);
  }

  return 0;
}
