// Search in a Row-wise and Column-wise Sorted Matrix (Matrix Binary Search).
// In a matrix where each row is sorted from left to right and each column
// is sorted from top to bottom:
//
// 1. Staircase Search (Saddleback / Elimination):
//    Start at the top-right corner (row = 0, col = cols - 1).
//    - If matrix[row][col] == target: element found!
//    - If matrix[row][col] > target: target must be in a column to the left,
//      so decrement col (eliminate current column).
//    - If matrix[row][col] < target: target must be in a row below,
//      so increment row (eliminate current row).
//    Time Complexity: O(rows + cols)
//    Space Complexity: O(1)
//
// 2. Binary Search on each row:
//    For each row, if target lies within [matrix[row][0], matrix[row][cols-1]],
//    perform standard binary search.
//    Time Complexity: O(rows * log(cols))
//    Space Complexity: O(1)
//
// 3. Strictly Sorted Matrix Binary Search (flattened 2D index mapping):
//    When the matrix is strictly sorted (first element of each row is greater
//    than the last element of the previous row), we can treat the entire
//    rows x cols matrix as a single 1D virtual sorted array of size (rows * cols).
//    Index mapping: row = mid / cols, col = mid % cols.
//    Time Complexity: O(log(rows * cols))
//    Space Complexity: O(1)
#include <stdbool.h>
#include <stdio.h>

typedef struct {
  int row;
  int col;
} SearchResult;

// Staircase Search: O(rows + cols) time, O(1) space
SearchResult searchRowColSorted(int rows, int cols, int matrix[rows][cols], int target) {
  SearchResult res = {-1, -1};
  if (rows <= 0 || cols <= 0)
    return res;

  int r = 0;
  int c = cols - 1;  // Start at top-right corner

  while (r < rows && c >= 0) {
    if (matrix[r][c] == target) {
      res.row = r;
      res.col = c;
      return res;
    } else if (matrix[r][c] > target) {
      c--;  // Eliminate current column
    } else {
      r++;  // Eliminate current row
    }
  }

  return res;
}

// Row-wise Binary Search: O(rows * log(cols)) time, O(1) space
SearchResult binarySearchRowWise(int rows, int cols, int matrix[rows][cols], int target) {
  SearchResult res = {-1, -1};

  for (int r = 0; r < rows; r++) {
    // Prune rows where target is definitely out of range
    if (target < matrix[r][0] || target > matrix[r][cols - 1])
      continue;

    int low = 0;
    int high = cols - 1;

    while (low <= high) {
      int mid = low + (high - low) / 2;
      if (matrix[r][mid] == target) {
        res.row = r;
        res.col = mid;
        return res;
      } else if (matrix[r][mid] < target) {
        low = mid + 1;
      } else {
        high = mid - 1;
      }
    }
  }

  return res;
}

// Binary Search for Strictly Sorted Matrix (LeetCode 74 style):
// Treats rows x cols matrix as a 1D sorted array of length (rows * cols)
SearchResult binarySearchStrictlySorted(int rows, int cols, int matrix[rows][cols], int target) {
  SearchResult res = {-1, -1};
  int low = 0;
  int high = rows * cols - 1;

  while (low <= high) {
    int mid = low + (high - low) / 2;
    int r = mid / cols;
    int c = mid % cols;

    if (matrix[r][c] == target) {
      res.row = r;
      res.col = c;
      return res;
    } else if (matrix[r][c] < target) {
      low = mid + 1;
    } else {
      high = mid - 1;
    }
  }

  return res;
}

void printMatrix(int rows, int cols, int matrix[rows][cols]) {
  for (int i = 0; i < rows; i++) {
    printf("  [ ");
    for (int j = 0; j < cols; j++) {
      printf("%3d ", matrix[i][j]);
    }
    printf("]\n");
  }
}

int main() {
  printf("====================================================\n");
  printf("  Binary Search in Row/Col-Sorted Matrix (C Demo)   \n");
  printf("====================================================\n\n");

  // Example 1: Row-wise and Column-wise Sorted Matrix (Young Tableau style)
  // Each row is sorted, and each column is sorted
  int matrix[5][5] = {
      { 1,  4,  7, 11, 15},
      { 2,  5,  8, 12, 19},
      { 3,  6,  9, 16, 22},
      {10, 13, 14, 17, 24},
      {18, 21, 23, 26, 30}
  };

  printf("5x5 Row- and Column-Sorted Matrix:\n");
  printMatrix(5, 5, matrix);
  printf("\n");

  int testTargets[] = {5, 16, 1, 30, 14, 20, 0, 35};
  int numTargets = sizeof(testTargets) / sizeof(testTargets[0]);

  printf("--- Staircase Elimination Search O(M + N) ---\n");
  for (int i = 0; i < numTargets; i++) {
    int target = testTargets[i];
    SearchResult res = searchRowColSorted(5, 5, matrix, target);
    if (res.row != -1) {
      printf("Target %2d found at row %d, col %d (matrix[%d][%d] = %d)\n",
             target, res.row, res.col, res.row, res.col, matrix[res.row][res.col]);
    } else {
      printf("Target %2d not found in matrix\n", target);
    }
  }

  printf("\n--- Row-wise Binary Search O(M log N) ---\n");
  for (int i = 0; i < numTargets; i++) {
    int target = testTargets[i];
    SearchResult res = binarySearchRowWise(5, 5, matrix, target);
    if (res.row != -1) {
      printf("Target %2d found at row %d, col %d\n", target, res.row, res.col);
    } else {
      printf("Target %2d not found in matrix\n", target);
    }
  }

  // Example 2: Strictly Sorted Matrix (1D flattened mapping)
  printf("\n--- Strictly Sorted Matrix Binary Search O(log(M * N)) ---\n");
  int strictlySorted[3][4] = {
      { 1,  3,  5,  7},
      {10, 11, 16, 20},
      {23, 30, 34, 60}
  };
  printf("3x4 Strictly Sorted Matrix:\n");
  printMatrix(3, 4, strictlySorted);
  printf("\n");

  int strictTargets[] = {3, 16, 60, 1, 13};
  for (int i = 0; i < 5; i++) {
    int t = strictTargets[i];
    SearchResult res = binarySearchStrictlySorted(3, 4, strictlySorted, t);
    if (res.row != -1) {
      printf("Target %2d found at row %d, col %d (strictlySorted[%d][%d] = %d)\n",
             t, res.row, res.col, res.row, res.col, strictlySorted[res.row][res.col]);
    } else {
      printf("Target %2d not found in matrix\n", t);
    }
  }

  return 0;
}
