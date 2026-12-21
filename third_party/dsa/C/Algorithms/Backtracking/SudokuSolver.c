// Sudoku solver, plain backtracking with no fancy constraint propagation.
// Scan for the first empty cell, try digits 1-9, recurse, and undo if
// it leads nowhere. Not the fastest approach for hard puzzles but
// simple and always correct.
#include <stdio.h>

#define N 9

// num is legal at (row, col) if it doesn't already appear in that row,
// that column, or the 3x3 box the cell belongs to
int isSafe(int grid[N][N], int row, int col, int num) {
  for (int x = 0; x < N; x++) {
    if (grid[row][x] == num || grid[x][col] == num) {
      return 0;
    }
  }

  // round down to the top-left corner of this cell's 3x3 box
  int startRow = row - row % 3;
  int startCol = col - col % 3;

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (grid[startRow + i][startCol + j] == num) {
        return 0;
      }
    }
  }

  return 1;
}

int solveSudoku(int grid[N][N]) {
  for (int row = 0; row < N; row++) {
    for (int col = 0; col < N; col++) {
      if (grid[row][col] == 0) {
        for (int num = 1; num <= 9; num++) {
          if (isSafe(grid, row, col, num)) {
            grid[row][col] = num;

            if (solveSudoku(grid)) {
              return 1;
            }

            grid[row][col] = 0;  // that digit didn't work out, try the next
          }
        }

        // none of 1-9 fit here, so this whole branch is a dead end
        return 0;
      }
    }
  }

  // no empty cells left means the board is fully and correctly filled
  return 1;
}

void printGrid(int grid[N][N]) {
  for (int row = 0; row < N; row++) {
    for (int col = 0; col < N; col++) {
      printf("%d ", grid[row][col]);
    }
    printf("\n");
  }
}

int main() {
  int grid[N][N] = {
    {5, 3, 0, 0, 7, 0, 0, 0, 0},
    {6, 0, 0, 1, 9, 5, 0, 0, 0},
    {0, 9, 8, 0, 0, 0, 0, 6, 0},
    {8, 0, 0, 0, 6, 0, 0, 0, 3},
    {4, 0, 0, 8, 0, 3, 0, 0, 1},
    {7, 0, 0, 0, 2, 0, 0, 0, 6},
    {0, 6, 0, 0, 0, 0, 2, 8, 0},
    {0, 0, 0, 4, 1, 9, 0, 0, 5},
    {0, 0, 0, 0, 8, 0, 0, 7, 9}
  };

  if (solveSudoku(grid)) {
    printGrid(grid);
  } else {
    printf("No solution exists\n");
  }

  return 0;
}
