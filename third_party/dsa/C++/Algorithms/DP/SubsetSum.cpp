// Subset Sum - does some subset of the array add up to exactly `sum`?
// dp[i][j] = true if the first i elements can make sum j. Basically the
// 0/1 knapsack idea but tracking reachability instead of a max value.
// O(n * sum).
#include <iostream>
#include <vector>
using namespace std;

// Negative set numbers are skipped.
bool subsetSum(vector<int> &set, int sum) {
  int n = set.size();
  vector<vector<bool>> dp(n + 1, vector<bool>(sum + 1, false));

  // sum 0 is always reachable - just pick the empty subset
  for (int i = 0; i <= n; i++) {
    dp[i][0] = true;
  }

  for (int i = 1; i <= n; i++) {
    for (int j = 1; j <= sum; j++) {
      if (set[i - 1] < 0 || set[i - 1] > j) {
        dp[i][j] = dp[i - 1][j];  // too big to include, forced to skip it
      } else {
        // either skip this element, or use it and see if the rest can
        // make up the remainder
        dp[i][j] = dp[i - 1][j] || dp[i - 1][j - set[i - 1]];
      }
    }
  }

  return dp[n][sum];
}

int main() {
  vector<int> set = {3, 34, 4, 12, 5, 2};
  int sum = 9;

  if (subsetSum(set, sum)) {
    cout << "A subset with sum " << sum << " exists" << endl;
  } else {
    cout << "No subset with sum " << sum << " exists" << endl;
  }

  return 0;
}
