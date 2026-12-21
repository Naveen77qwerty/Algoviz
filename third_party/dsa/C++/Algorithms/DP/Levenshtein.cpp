// Levenshtein distance - minimum single-character edits (insert,
// delete, substitute) to turn string a into string b. dp[i][j] is the
// edit distance between a's first i chars and b's first j chars.
// O(m*n) time and space.
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
using namespace std;

int levenshtein(string &a, string &b) {
    int m = a.size(), n = b.size();
    vector<vector<int>> dp(m + 1, vector<int>(n + 1, 0));

    // turning an i-length prefix into empty (or vice versa) costs
    // exactly i deletions/insertions - the base cases along each edge
    for (int i = 0; i <= m; i++)
        dp[i][0] = i;
    for (int j = 0; j <= n; j++)
        dp[0][j] = j;

    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            // characters already match, no edit needed here
            if (a[i - 1] == b[j - 1])
                dp[i][j] = dp[i - 1][j - 1];
            else
                // otherwise pick whichever of substitute/delete/insert is cheapest
                dp[i][j] = 1 + min({dp[i - 1][j - 1], dp[i - 1][j], dp[i][j - 1]});
        }
    }

    return dp[m][n];
}

int main() {
    string a = "sunday";
    string b = "saturday";

    cout << "Edit distance: " << levenshtein(a, b) << endl;
    return 0;
}
