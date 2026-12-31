// 0/1 Knapsack - classic DP, each item is either taken whole or not at
// all (no fractional picks, that'd be the greedy version). dp[i][w] is
// the best value using the first i items with capacity w. O(n * capacity).
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

// Items with negative weights are skipped.
int knapsack01(vector<int> &weights, vector<int> &values, int capacity) {
    int n = weights.size();
    // dp is zero-initialized, which already covers the "0 items" and
    // "0 capacity" base cases (value is 0 either way) without a separate check
    vector<vector<int>> dp(n + 1, vector<int>(capacity + 1, 0));

    for (int i = 1; i <= n; i++) {
        for (int w = 0; w <= capacity; w++) {
            // item i fits: either take it (add its value, use remaining
            // capacity from the rest) or skip it - keep whichever is better
            if (weights[i - 1] >= 0 && weights[i - 1] <= w)
                dp[i][w] = max(values[i - 1] + dp[i - 1][w - weights[i - 1]], dp[i - 1][w]);
            else
                dp[i][w] = dp[i - 1][w];  // doesn't fit, so skipping is forced
        }
    }

    return dp[n][capacity];
}

int main() {
    vector<int> weights = {1, 3, 4, 5};
    vector<int> values = {1, 4, 5, 7};
    int capacity = 7;

    cout << "Maximum value: " << knapsack01(weights, values, capacity) << endl;
    return 0;
}
