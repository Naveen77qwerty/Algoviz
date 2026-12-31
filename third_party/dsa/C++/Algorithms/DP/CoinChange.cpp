// Minimum-coins Coin Change - the DP version, not the greedy one.
// Greedy (always take the biggest coin that fits) fails for weird coin
// sets, so instead dp[i] tracks the fewest coins needed to make amount
// i, built up from smaller amounts. O(amount * coins.size()).
#include <iostream>
#include <vector>
#include <climits>
using namespace std;

int coinChange(vector<int> &coins, int amount) {
  if (amount < 0)
    return -1;
  vector<int> dp(amount + 1, INT_MAX);  // INT_MAX means "not reachable yet"
  dp[0] = 0;  // zero coins needed to make amount 0

  for (int i = 1; i <= amount; i++) {
    for (int coin : coins) {
      // only usable if it fits and the remainder is actually reachable
      if (coin > 0 && coin <= i && dp[i - coin] != INT_MAX) {
        dp[i] = min(dp[i], dp[i - coin] + 1);
      }
    }
  }

  return dp[amount] == INT_MAX ? -1 : dp[amount];
}

int main() {
  vector<int> coins = {1, 3, 4};
  int amount = 6;

  int result = coinChange(coins, amount);

  if (result != -1) {
    cout << "Minimum coins required: " << result << endl;
  } else {
    cout << "No combination of coins can make the amount" << endl;
  }

  return 0;
}
