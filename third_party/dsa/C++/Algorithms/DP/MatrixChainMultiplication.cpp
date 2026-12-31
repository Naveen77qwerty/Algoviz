// Matrix Chain Multiplication - the matrices themselves aren't
// multiplied here, we're just figuring out the cheapest order to
// parenthesize the chain so the total scalar multiplication count is
// minimized (multiplication is associative but the cost isn't the same
// for every grouping). dims[i-1] x dims[i] gives matrix i's shape.
// dp[i][j] = min cost to multiply matrices i..j. O(n^3).
#include <climits>
#include <iostream>
#include <vector>
using namespace std;

int matrixChainMultiplication(vector<int> &dims) {
    int n = dims.size();
    if (n < 2)
        return 0;  // fewer than two sizes describe no matrices

    vector<vector<int>> dp(n, vector<int>(n, 0));

    // build up by chain length - you need every shorter subchain's
    // answer before you can compute a longer one
    for (int len = 2; len < n; len++) {
        for (int i = 1; i < n - len + 1; i++) {
            int j = i + len - 1;
            dp[i][j] = INT_MAX;

            // try every split point k: multiply (i..k) and (k+1..j)
            // separately, then combine the two resulting matrices
            for (int k = i; k < j; k++) {
                int cost = dp[i][k] + dp[k + 1][j] + dims[i - 1] * dims[k] * dims[j];
                dp[i][j] = min(dp[i][j], cost);
            }
        }
    }

    return dp[1][n - 1];
}

int main() {
    vector<int> dims = {40, 20, 30, 10, 30};

    cout << "Minimum multiplications: " << matrixChainMultiplication(dims) << endl;
    return 0;
}
