// N-Queens with bitmasks.
// The existing NQueens.cpp checks safety by scanning the board. Here three
// integers record which columns and which two diagonal directions are
// already attacked, one bit per column:
//   cols  - columns holding a queen
//   diag1 - "\" diagonals, shifted left by one as we go down a row
//   diag2 - "/" diagonals, shifted right by one as we go down a row
// Free squares in a row = ~(cols | diag1 | diag2) & mask, and
// (free & -free) pulls out the lowest free square. No loops to test safety,
// so it is much faster. This version counts all solutions.
#include <iostream>
using namespace std;

/**
 * Counts N-Queens solutions by placing one queen per row using bitmasks (bit
 * i = column i). Time O(N!) worst case, far fewer in practice because
 * attacked squares are pruned.
 *
 * @param n board size (N)
 * @param row row currently being filled
 * @param cols bitmask of columns already holding a queen
 * @param diag1 bitmask of columns attacked along '\' diagonals in this row
 * @param diag2 bitmask of columns attacked along '/' diagonals in this row
 * @return number of complete placements reachable from this partial board
 */
int solve(int n, int row, int cols, int diag1, int diag2) {
    if (n < 0 || n > 30) {
        cout << "Board size must be between 0 and 30.\n";
        return 0;
    }
    if (row == n)
        return 1;  // all n queens placed

    int mask = (1 << n) - 1;
    int free = ~(cols | diag1 | diag2) & mask;
    int count = 0;

    while (free) {
        int bit = free & -free;  // lowest free square
        free -= bit;
        count += solve(n, row + 1, cols | bit, ((diag1 | bit) << 1) & mask,
                       (diag2 | bit) >> 1);
    }
    return count;
}

int main() {
    for (int n = 1; n <= 10; n++)
        cout << "N = " << n << " -> " << solve(n, 0, 0, 0, 0) << " solutions\n";
    return 0;
}
