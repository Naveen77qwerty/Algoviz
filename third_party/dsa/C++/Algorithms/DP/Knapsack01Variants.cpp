// 0/1 Knapsack - other ways to solve it (the existing Knapsack01.cpp is
// the 2D bottom-up table).
//   top-down      : recursion with memo[i][w] = best value using items
//                   i..n-1 with capacity w. Skips states never reached.
//   1D space-opt  : row i of the table only depends on row i-1, so one
//                   array is enough - as long as capacity is looped from
//                   high to low, so an item isn't counted twice.
// Both O(n * capacity); the 1D one needs O(capacity) memory.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

/**
 * Best total value for the 0/1 knapsack, via memoised recursion over (item,
 * remaining capacity). Time O(n * capacity).
 *
 * @param wt item weights
 * @param val item values
 * @param i index of the item being decided
 * @param w capacity still free
 * @param memo memo[i][w], -1 if not computed yet
 * @return best value achievable from items i.. with w capacity left
 */
// Items with negative weights are skipped.
int topDown(const vector<int> &wt, const vector<int> &val, int i, int w,
            vector<vector<int>> &memo) {
    if (i == (int)wt.size())  // not w == 0 too: an item that weighs nothing still fits
        return 0;
    if (memo[i][w] != -1)
        return memo[i][w];

    int best = topDown(wt, val, i + 1, w, memo);  // skip item i
    if (wt[i] >= 0 && wt[i] <= w)                               // or take it
        best = max(best, val[i] + topDown(wt, val, i + 1, w - wt[i], memo));
    return memo[i][w] = best;
}

/**
 * Best total value for the 0/1 knapsack using a single 1D table. Time O(n *
 * capacity), space O(capacity).
 *
 * @param wt item weights
 * @param val item values
 * @param capacity knapsack capacity
 * @return best total value that fits in the knapsack
 */
int spaceOptimized(const vector<int> &wt, const vector<int> &val, int capacity) {
    vector<int> dp(capacity + 1, 0);
    for (size_t i = 0; i < wt.size(); i++)
        for (int w = capacity; wt[i] >= 0 && w >= wt[i]; w--)  // descending: dp[w - wt[i]] is still last row's
            dp[w] = max(dp[w], dp[w - wt[i]] + val[i]);
    return dp[capacity];
}

int main() {
    vector<int> wt = {1, 3, 4, 5};
    vector<int> val = {1, 4, 5, 7};
    int capacity = 7;

    vector<vector<int>> memo(wt.size(), vector<int>(capacity + 1, -1));
    cout << "Top-down best value:      " << topDown(wt, val, 0, capacity, memo) << "\n";
    cout << "1D space-optimized value: " << spaceOptimized(wt, val, capacity) << "\n";
    return 0;
}
