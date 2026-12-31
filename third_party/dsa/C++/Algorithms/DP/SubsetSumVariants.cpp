// Subset Sum - other ways to solve it (the existing SubsetSum.cpp is the
// 2D bottom-up table).
//   top-down     : memo[i][s] = can items i..n-1 make sum s?
//   1D space-opt : dp[s] = "sum s is reachable". Loop s from high to low
//                  so each item is used at most once. O(target) memory.
// Both O(n * target).
#include <iostream>
#include <vector>
using namespace std;

/**
 * Can some subset of arr[i..] add up to sum? Memoised recursion. Time O(n *
 * sum).
 *
 * @param arr input numbers
 * @param i index of the element being decided
 * @param sum amount still to reach
 * @param memo memo[i][sum]: -1 unknown, 0 false, 1 true
 * @return true if the remaining sum can be reached
 */
// Negative set numbers are skipped.
bool topDown(const vector<int> &arr, size_t i, int sum, vector<vector<int>> &memo) {
    if (sum == 0)
        return true;
    if (i == arr.size() || sum < 0)
        return false;
    if (memo[i][sum] != -1)
        return memo[i][sum];

    bool result = (arr[i] >= 0 && topDown(arr, i + 1, sum - arr[i], memo)) ||  // take
                  topDown(arr, i + 1, sum, memo);             // skip
    memo[i][sum] = result;
    return result;
}

/**
 * Can some subset of arr add up to target? Uses a single 1D reachability
 * table. Time O(n * target), space O(target).
 *
 * @param arr input numbers
 * @param target sum to reach
 * @return true if a subset sums to target
 */
bool spaceOptimized(const vector<int> &arr, int target) {
    vector<bool> dp(target + 1, false);
    dp[0] = true;  // empty subset makes 0
    for (int x : arr)
        for (int s = target; x >= 0 && s >= x; s--)
            if (dp[s - x])
                dp[s] = true;
    return dp[target];
}

int main() {
    vector<int> arr = {3, 34, 4, 12, 5, 2};

    for (int target : {9, 30, 13}) {
        vector<vector<int>> memo(arr.size(), vector<int>(target + 1, -1));
        cout << "Target " << target << " -> top-down: " << (topDown(arr, 0, target, memo) ? "yes" : "no")
             << ", 1D: " << (spaceOptimized(arr, target) ? "yes" : "no") << "\n";
    }
    return 0;
}
