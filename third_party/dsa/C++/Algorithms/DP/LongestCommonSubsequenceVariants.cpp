// Longest Common Subsequence - other ways to solve it (the existing
// LongestCommonSubsequence.cpp is the 2D bottom-up table).
//   top-down      : memo[i][j] = LCS of a[i..] and b[j..].
//   2-row space   : each row of the table only needs the previous row, so
//                   keep two rows and swap. Length only (you can't
//                   backtrack the actual string from two rows).
// Both O(m * n) time; the second needs O(n) memory.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

/**
 * LCS length of a[i..] and b[j..] via memoised recursion. Time O(m * n).
 *
 * @param a first string
 * @param b second string
 * @param i current position in a
 * @param j current position in b
 * @param memo memo[i][j], -1 if not computed yet
 * @return length of the longest common subsequence of the two suffixes
 */
int topDown(const string &a, const string &b, size_t i, size_t j,
            vector<vector<int>> &memo) {
    if (i == a.size() || j == b.size())
        return 0;
    if (memo[i][j] != -1)
        return memo[i][j];

    if (a[i] == b[j])
        return memo[i][j] = 1 + topDown(a, b, i + 1, j + 1, memo);
    return memo[i][j] = max(topDown(a, b, i + 1, j, memo), topDown(a, b, i, j + 1, memo));
}

/**
 * LCS length keeping only two table rows. Time O(m * n), space O(n).
 *
 * @param a first string
 * @param b second string
 * @return length of the longest common subsequence (length only, not the string itself)
 */
int twoRow(const string &a, const string &b) {
    size_t m = a.size(), n = b.size();
    vector<int> prev(n + 1, 0), cur(n + 1, 0);

    for (size_t i = 1; i <= m; i++) {
        for (size_t j = 1; j <= n; j++) {
            if (a[i - 1] == b[j - 1])
                cur[j] = prev[j - 1] + 1;
            else
                cur[j] = max(prev[j], cur[j - 1]);
        }
        swap(prev, cur);
    }
    return prev[n];
}

int main() {
    string a = "AGGTAB", b = "GXTXAYB";

    vector<vector<int>> memo(a.size(), vector<int>(b.size(), -1));
    cout << "Top-down LCS length:  " << topDown(a, b, 0, 0, memo) << "\n";
    cout << "Two-row LCS length:   " << twoRow(a, b) << "\n";
    return 0;
}
