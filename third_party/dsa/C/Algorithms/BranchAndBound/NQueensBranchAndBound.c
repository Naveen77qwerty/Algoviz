// N-Queens again, but pruned harder than the plain backtracking version:
// instead of re-scanning the whole board for conflicts on every
// placement, we keep boolean "used" arrays for each column and each of
// the two diagonal directions, so a safety check is O(1) instead of
// O(n). Each of the 2N-1 diagonals in each direction gets its own
// fixed index (row - col + n - 1 and row + col), which is the standard
// trick for indexing diagonals in an array.
#include <stdio.h>

#define N 8

int board[N][N];
int colUsed[N];
int diag1Used[2 * N - 1];  // "\" diagonals, indexed by row - col + n - 1
int diag2Used[2 * N - 1];  // "/" diagonals, indexed by row + col

int solveNQueens(int row, int n) {
  if (row == n) {
    return 1;  // placed a queen in every row without conflicts
  }

  for (int col = 0; col < n; col++) {
    int d1 = row - col + n - 1;
    int d2 = row + col;

    if (!colUsed[col] && !diag1Used[d1] && !diag2Used[d2]) {
      board[row][col] = 1;
      colUsed[col] = diag1Used[d1] = diag2Used[d2] = 1;

      if (solveNQueens(row + 1, n)) {
        return 1;
      }

      // backtrack: free up the column/diagonals so later branches can use them
      board[row][col] = 0;
      colUsed[col] = diag1Used[d1] = diag2Used[d2] = 0;
    }
  }

  return 0;
}

void printSolution(int n) {
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      printf("%c ", board[i][j] ? 'Q' : '.');
    }
    printf("\n");
  }
}

int main() {
  int n = N;

  if (solveNQueens(0, n)) {
    printSolution(n);
  } else {
    printf("No solution exists\n");
  }

  return 0;
}
