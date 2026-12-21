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
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

// Staircase Search: O(rows + cols) time, O(1) auxiliary space
// Returns pair<int, int>{row, col} if found, otherwise {-1, -1}
pair<int, int> searchRowColSorted(const vector<vector<int>> &matrix, int target) {
    if (matrix.empty() || matrix[0].empty()) {
        return {-1, -1};
    }

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    int r = 0;
    int c = cols - 1;  // Start at top-right corner

    while (r < rows && c >= 0) {
        if (matrix[r][c] == target) {
            return {r, c};
        } else if (matrix[r][c] > target) {
            c--;  // Eliminate current column
        } else {
            r++;  // Eliminate current row
        }
    }

    return {-1, -1};
}

// Row-wise Binary Search: O(rows * log(cols)) time, O(1) auxiliary space
pair<int, int> binarySearchRowWise(const vector<vector<int>> &matrix, int target) {
    if (matrix.empty() || matrix[0].empty()) {
        return {-1, -1};
    }

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());

    for (int r = 0; r < rows; r++) {
        // Prune rows where target is definitely out of bounds
        if (target < matrix[r][0] || target > matrix[r][cols - 1]) {
            continue;
        }

        int low = 0;
        int high = cols - 1;

        while (low <= high) {
            int mid = low + (high - low) / 2;
            if (matrix[r][mid] == target) {
                return {r, mid};
            } else if (matrix[r][mid] < target) {
                low = mid + 1;
            } else {
                high = mid - 1;
            }
        }
    }

    return {-1, -1};
}

// Strictly Sorted Matrix Binary Search (LeetCode 74 style):
// Treats rows x cols matrix as a 1D virtual sorted array of size (rows * cols).
// Time: O(log(rows * cols)), Space: O(1)
pair<int, int> binarySearchStrictlySorted(const vector<vector<int>> &matrix, int target) {
    if (matrix.empty() || matrix[0].empty()) {
        return {-1, -1};
    }

    int rows = static_cast<int>(matrix.size());
    int cols = static_cast<int>(matrix[0].size());
    int low = 0;
    int high = rows * cols - 1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        int r = mid / cols;
        int c = mid % cols;

        if (matrix[r][c] == target) {
            return {r, c};
        } else if (matrix[r][c] < target) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }

    return {-1, -1};
}

void printMatrix(const vector<vector<int>> &matrix) {
    for (const auto &row : matrix) {
        cout << "  [ ";
        for (int val : row) {
            cout << setw(3) << val << " ";
        }
        cout << "]\n";
    }
}

int main() {
    cout << "====================================================\n";
    cout << "  Binary Search in Row/Col-Sorted Matrix (C++ Demo) \n";
    cout << "====================================================\n\n";

    // Example 1: Row-wise and Column-wise Sorted Matrix
    vector<vector<int>> matrix = {
        { 1,  4,  7, 11, 15},
        { 2,  5,  8, 12, 19},
        { 3,  6,  9, 16, 22},
        {10, 13, 14, 17, 24},
        {18, 21, 23, 26, 30}
    };

    cout << "5x5 Row- and Column-Sorted Matrix:\n";
    printMatrix(matrix);
    cout << "\n";

    vector<int> testTargets = {5, 16, 1, 30, 14, 20, 0, 35};

    cout << "--- Staircase Elimination Search O(M + N) ---\n";
    for (int target : testTargets) {
        pair<int, int> res = searchRowColSorted(matrix, target);
        if (res.first != -1) {
            cout << "Target " << setw(2) << target << " found at row " << res.first
                 << ", col " << res.second << " (matrix[" << res.first << "]["
                 << res.second << "] = " << matrix[res.first][res.second] << ")\n";
        } else {
            cout << "Target " << setw(2) << target << " not found in matrix\n";
        }
    }

    cout << "\n--- Row-wise Binary Search O(M log N) ---\n";
    for (int target : testTargets) {
        pair<int, int> res = binarySearchRowWise(matrix, target);
        if (res.first != -1) {
            cout << "Target " << setw(2) << target << " found at row " << res.first
                 << ", col " << res.second << "\n";
        } else {
            cout << "Target " << setw(2) << target << " not found in matrix\n";
        }
    }

    // Example 2: Strictly Sorted Matrix
    cout << "\n--- Strictly Sorted Matrix Binary Search O(log(M * N)) ---\n";
    vector<vector<int>> strictlySorted = {
        { 1,  3,  5,  7},
        {10, 11, 16, 20},
        {23, 30, 34, 60}
    };

    cout << "3x4 Strictly Sorted Matrix:\n";
    printMatrix(strictlySorted);
    cout << "\n";

    vector<int> strictTargets = {3, 16, 60, 1, 13};
    for (int target : strictTargets) {
        pair<int, int> res = binarySearchStrictlySorted(strictlySorted, target);
        if (res.first != -1) {
            cout << "Target " << setw(2) << target << " found at row " << res.first
                 << ", col " << res.second << " (strictlySorted[" << res.first
                 << "][" << res.second << "] = "
                 << strictlySorted[res.first][res.second] << ")\n";
        } else {
            cout << "Target " << setw(2) << target << " not found in matrix\n";
        }
    }

    return 0;
}
