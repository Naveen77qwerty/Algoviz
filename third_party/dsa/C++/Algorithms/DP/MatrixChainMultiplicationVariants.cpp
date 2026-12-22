// Matrix Chain Multiplication - top-down version (the existing
// MatrixChainMultiplication.cpp is the bottom-up table).
// memo[i][j] = fewest scalar multiplications to multiply matrices i..j,
// found by trying every split point k. Recursion only visits the
// sub-chains it actually needs. O(n^3).
// Matrix i has dimensions dims[i-1] x dims[i].
#include <climits>
#include <iostream>
#include <vector>
using namespace std;

/**
 * Cheapest way to multiply matrices i..j, via memoised recursion over split
 * points. Time O(n^3).
 *
 * @param dims chain dimensions; matrix k is dims[k-1] x dims[k]
 * @param i first matrix in the sub-chain
 * @param j last matrix in the sub-chain
 * @param memo memo[i][j], -1 if not computed yet
 * @return minimum number of scalar multiplications for the sub-chain
 */
int topDown(const vector<int> &dims, int i, int j, vector<vector<int>> &memo) {
    if (i == j)
        return 0;  // single matrix: nothing to multiply
    if (memo[i][j] != -1)
        return memo[i][j];

    int best = INT_MAX;
    for (int k = i; k < j; k++) {
        int cost = topDown(dims, i, k, memo) + topDown(dims, k + 1, j, memo) +
                   dims[i - 1] * dims[k] * dims[j];
        best = min(best, cost);
    }
    return memo[i][j] = best;
}

int main() {
    vector<int> dims = {40, 20, 30, 10, 30};  // 4 matrices
    int n = dims.size();

    vector<vector<int>> memo(n, vector<int>(n, -1));
    cout << "Minimum multiplications (top-down): " << topDown(dims, 1, n - 1, memo) << "\n";
    return 0;
}
