// Levenshtein (edit distance) - other ways to solve it (the existing
// Levenshtein.cpp is the 2D bottom-up table).
//   top-down    : memo[i][j] = edit distance between a[i..] and b[j..].
//   2-row space : each row only needs the previous row, so O(n) memory.
// Both O(m * n) time.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

/**
 * Edit distance between a[i..] and b[j..] via memoised recursion. Time O(m *
 * n).
 *
 * @param a first string
 * @param b second string
 * @param i current position in a
 * @param j current position in b
 * @param memo memo[i][j], -1 if not computed yet
 * @return minimum insertions, deletions and replacements to turn a[i..] into b[j..]
 */
int topDown(const string &a, const string &b, size_t i, size_t j,
            vector<vector<int>> &memo) {
    if (i == a.size())
        return b.size() - j;  // insert everything left in b
    if (j == b.size())
        return a.size() - i;  // delete everything left in a
    if (memo[i][j] != -1)
        return memo[i][j];

    if (a[i] == b[j])
        return memo[i][j] = topDown(a, b, i + 1, j + 1, memo);
    return memo[i][j] = 1 + min({topDown(a, b, i + 1, j, memo),       // delete
                                 topDown(a, b, i, j + 1, memo),       // insert
                                 topDown(a, b, i + 1, j + 1, memo)});  // replace
}

/**
 * Edit distance between two strings keeping only two table rows. Time O(m *
 * n), space O(n).
 *
 * @param a first string
 * @param b second string
 * @return minimum number of single-character edits to turn a into b
 */
int twoRow(const string &a, const string &b) {
    size_t m = a.size(), n = b.size();
    vector<int> prev(n + 1), cur(n + 1);

    for (size_t j = 0; j <= n; j++)
        prev[j] = j;  // empty a -> b[0..j): j inserts

    for (size_t i = 1; i <= m; i++) {
        cur[0] = i;
        for (size_t j = 1; j <= n; j++) {
            if (a[i - 1] == b[j - 1])
                cur[j] = prev[j - 1];
            else
                cur[j] = 1 + min({prev[j], cur[j - 1], prev[j - 1]});
        }
        swap(prev, cur);
    }
    return prev[n];
}

int main() {
    string a = "kitten", b = "sitting";

    vector<vector<int>> memo(a.size(), vector<int>(b.size(), -1));
    cout << "Top-down distance: " << topDown(a, b, 0, 0, memo) << "\n";
    cout << "Two-row distance:  " << twoRow(a, b) << "\n";
    return 0;
}
