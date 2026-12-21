// Longest Common Subsequence - not substring, so the matched characters
// don't have to be contiguous, just in the same relative order in both
// strings. dp[i][j] = LCS length using a's first i chars and b's first
// j chars. O(m*n).
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

int lcs(string &a, string &b) {
    int m = a.size(), n = b.size();
    vector<vector<int>> dp(m + 1, vector<int>(n + 1, 0));

    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            // characters line up, extend the subsequence found so far
            if (a[i - 1] == b[j - 1])
                dp[i][j] = dp[i - 1][j - 1] + 1;
            else
                // otherwise the best we can do is whatever we already had
                // by dropping one character from either string
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
        }
    }

    return dp[m][n];
}

int main() {
    string a = "AGGTAB";
    string b = "GXTXAYB";

    cout << "Length of LCS: " << lcs(a, b) << endl;
    return 0;
}
