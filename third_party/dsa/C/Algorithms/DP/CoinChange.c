// Coin Change (minimum coins to make an amount) - bottom-up DP.
// dp[i] = fewest coins needed to make amount i, built up from dp[0] = 0.
// For each amount we just try every coin and see if using it (plus
// whatever it takes to make the rest) beats what we've got. O(amount * coins).
#include <stdio.h>
#include <limits.h>

int min(int a, int b) {
  return a < b ? a : b;
}

int coinChange(int coins[], int n, int amount) {
  if (amount < 0)
    return -1;
  int dp[amount + 1];
  dp[0] = 0;  // zero amount needs zero coins, trivially

  for (int i = 1; i <= amount; i++) {
    dp[i] = INT_MAX;  // start as "unreachable" until a coin proves otherwise

    for (int j = 0; j < n; j++) {
      // only consider coins that fit, and only if the remainder is itself reachable
      if (coins[j] > 0 && coins[j] <= i && dp[i - coins[j]] != INT_MAX) {
        dp[i] = min(dp[i], dp[i - coins[j]] + 1);
      }
    }
  }

  return dp[amount] == INT_MAX ? -1 : dp[amount];
}

int main() {
  int coins[] = {1, 3, 4};
  int n = sizeof(coins) / sizeof(coins[0]);
  int amount = 6;

  int result = coinChange(coins, n, amount);

  if (result != -1) {
    printf("Minimum coins required: %d\n", result);
  } else {
    printf("No combination of coins can make the amount\n");
  }

  return 0;
}
