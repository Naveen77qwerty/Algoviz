// Sudoku solver via backtracking: scan for the next empty cell, try
// digits 1-9 in it, and recurse. If nothing works out further down the
// grid, undo and try the next digit. The 3x3 box check below is what
// distinguishes Sudoku's constraint set from a plain Latin-square fill.
#include <iostream>
#include <vector>
using namespace std;

int N = 9;

// num is only legal here if it's not already used in this row, this
// column, or the 3x3 box the cell belongs to
bool isSafe(vector<vector<int>> &grid, int row, int col, int num) {
  for (int x = 0; x < N; x++) {
    if (grid[row][x] == num || grid[x][col] == num) {
      return false;
    }
  }

  // round row/col down to the top-left corner of their 3x3 box
  int startRow = row - row % 3;
  int startCol = col - col % 3;

  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (grid[startRow + i][startCol + j] == num) {
        return false;
      }
    }
  }

  return true;
}

// finds the first blank cell, tries every digit in it, and recurses -
// once we get all the way through with no blanks left, the grid is solved
bool solveCells(vector<vector<int>> &grid) {
  for (int row = 0; row < N; row++) {
    for (int col = 0; col < N; col++) {
      if (grid[row][col] == 0) {
        for (int num = 1; num <= 9; num++) {
          if (isSafe(grid, row, col, num)) {
            grid[row][col] = num;

            if (solveCells(grid)) {
              return true;
            }

            grid[row][col] = 0;  // dead end, reset and try the next digit
          }
        }

        // none of 1-9 worked for this cell, so this branch is a bust
        return false;
      }
    }
  }

  return true;  // no empty cells left means the puzzle is fully solved
}

// the digits given must break no rule either: isSafe() only ever checks the
// ones the search places, so a grid given 5 twice in a row could be filled
// around it and look solved. Each given digit is checked against the rest.
bool validGrid(vector<vector<int>> &grid) {
  for (int row = 0; row < N; row++) {
    for (int col = 0; col < N; col++) {
      int num = grid[row][col];
      if (num == 0)
        continue;
      if (num < 1 || num > 9)
        return false;
      grid[row][col] = 0;  // so it is not compared with itself
      bool ok = isSafe(grid, row, col, num);
      grid[row][col] = num;
      if (!ok)
        return false;
    }
  }
  return true;
}

bool solveSudoku(vector<vector<int>> &grid) {
  return validGrid(grid) && solveCells(grid);
}

void printGrid(vector<vector<int>> &grid) {
  for (int row = 0; row < N; row++) {
    for (int col = 0; col < N; col++) {
      cout << grid[row][col] << " ";
    }
    cout << endl;
  }
}

int main() {
  vector<vector<int>> grid = {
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
    cout << "No solution exists" << endl;
  }

  return 0;
}
