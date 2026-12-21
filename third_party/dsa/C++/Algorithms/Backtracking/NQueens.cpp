// Classic N-Queens: place N queens on an N x N board so none attack
// each other. Because two queens only clash if they share a row,
// column, or diagonal, and we place exactly one queen per row by
// construction, isSafe only ever needs to look upward - the rows
// below the current one are still empty.
#include <iostream>
#include <vector>
using namespace std;

// only checks rows above the current one, since lower rows haven't been touched yet
bool isSafe(vector<vector<int>> &board, int row, int col, int n) {
  for (int i = 0; i < row; i++) {
    if (board[i][col]) {
      return false;
    }
  }

  // walk the up-left diagonal
  for (int i = row, j = col; i >= 0 && j >= 0; i--, j--) {
    if (board[i][j]) {
      return false;
    }
  }

  // walk the up-right diagonal
  for (int i = row, j = col; i >= 0 && j < n; i--, j++) {
    if (board[i][j]) {
      return false;
    }
  }

  return true;
}

// places queens row by row, backtracking whenever a row has no safe column left
bool solveNQueens(vector<vector<int>> &board, int row, int n) {
  if (row == n) {
    return true;  // every row got a queen, so we're done
  }

  for (int col = 0; col < n; col++) {
    if (isSafe(board, row, col, n)) {
      board[row][col] = 1;

      if (solveNQueens(board, row + 1, n)) {
        return true;
      }

      board[row][col] = 0;  // that column didn't pan out further down, undo and move on
    }
  }

  return false;
}

void printSolution(vector<vector<int>> &board, int n) {
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      cout << (board[i][j] ? 'Q' : '.') << " ";
    }
    cout << endl;
  }
}

int main() {
  int n = 8;
  vector<vector<int>> board(n, vector<int>(n, 0));

  if (solveNQueens(board, 0, n)) {
    printSolution(board, n);
  } else {
    cout << "No solution exists" << endl;
  }

  return 0;
}
