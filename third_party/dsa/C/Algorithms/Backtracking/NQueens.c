// Classic N-Queens: place N queens on an N x N board so none attack
// each other. Because two queens can only clash if they share a row,
// column, or diagonal, and we place one queen per row by construction,
// we only ever need to check the column and the two diagonals above
// the current row - everything below is still empty.
#include <stdio.h>

// only checks upward (rows < current row) since lower rows are unplaced
int isSafe(int board[][8], int row, int col, int n) {
  for (int i = 0; i < row; i++) {
    if (board[i][col]) {
      return 0;
    }
  }

  // up-left diagonal
  for (int i = row, j = col; i >= 0 && j >= 0; i--, j--) {
    if (board[i][j]) {
      return 0;
    }
  }

  // up-right diagonal
  for (int i = row, j = col; i >= 0 && j < n; i--, j++) {
    if (board[i][j]) {
      return 0;
    }
  }

  return 1;
}

// places queens row by row, backtracking whenever a row runs out of
// safe columns
int solveNQueens(int board[][8], int row, int n) {
  if (row == n) {
    return 1;  // ran out of rows, so every queen has been placed safely
  }

  for (int col = 0; col < n; col++) {
    if (isSafe(board, row, col, n)) {
      board[row][col] = 1;

      if (solveNQueens(board, row + 1, n)) {
        return 1;
      }

      board[row][col] = 0;  // didn't work out further down, undo and try next col
    }
  }

  return 0;
}

void printSolution(int board[][8], int n) {
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      printf("%c ", board[i][j] ? 'Q' : '.');
    }
    printf("\n");
  }
}

int main() {
  int n = 8;
  int board[8][8] = {0};

  if (solveNQueens(board, 0, n)) {
    printSolution(board, n);
  } else {
    printf("No solution exists\n");
  }

  return 0;
}
