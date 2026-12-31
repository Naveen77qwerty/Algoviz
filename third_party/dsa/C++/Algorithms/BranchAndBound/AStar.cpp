// A* pathfinding on a grid with 4-directional movement and uniform step
// cost. gScore is the actual cost from the source, heuristic is an
// admissible estimate of what's left to the destination (Manhattan
// distance works here since we can't move diagonally), and f = g + h
// decides which cell to expand next. This scans the whole grid each
// iteration to find the lowest f instead of using a real open-set /
// priority queue, so it's O(rows*cols) per step rather than O(log n) -
// fine for a small demo grid, not for anything bigger.
#include <climits>
#include <cmath>
#include <iostream>
#include <vector>
using namespace std;

// Manhattan distance - only admissible because movement is restricted to up/down/left/right
int heuristic(int x, int y, int destX, int destY) {
    return abs(x - destX) + abs(y - destY);
}

// in bounds and not a wall (grid value 0 = walkable, 1 = blocked)
bool isValid(int x, int y, vector<vector<int>> &grid) {
    int rows = grid.size(), cols = grid[0].size();
    return x >= 0 && x < rows && y >= 0 && y < cols && grid[x][y] == 0;
}

// walks the parent pointers back to the source, printing on the way back
// out of the recursion so the path prints in source-to-dest order
void printPath(vector<vector<int>> &parentX, vector<vector<int>> &parentY, int x, int y, int srcX, int srcY) {
    if (x == srcX && y == srcY) {
        cout << "(" << x << ", " << y << ") ";
        return;
    }
    printPath(parentX, parentY, parentX[x][y], parentY[x][y], srcX, srcY);
    cout << "(" << x << ", " << y << ") ";
}

void aStar(vector<vector<int>> &grid, int srcX, int srcY, int destX, int destY) {
    int rows = grid.size(), cols = grid[0].size();
    // a start in a wall (or off the grid) has no way out: without this the
    // search set its gScore to 0 and walked out of the wall all the same
    if (srcX < 0 || srcX >= rows || srcY < 0 || srcY >= cols || grid[srcX][srcY] != 0) {
        cout << "No path found" << endl;
        return;
    }
    vector<vector<bool>> closed(rows, vector<bool>(cols, false));  // cells already finalized
    vector<vector<int>> gScore(rows, vector<int>(cols, INT_MAX));  // "unreachable" until proven otherwise
    vector<vector<int>> parentX(rows, vector<int>(cols, -1));
    vector<vector<int>> parentY(rows, vector<int>(cols, -1));

    gScore[srcX][srcY] = 0;
    parentX[srcX][srcY] = srcX;
    parentY[srcX][srcY] = srcY;

    // the four cardinal directions, paired up by index
    int dx[] = {-1, 1, 0, 0};
    int dy[] = {0, 0, -1, 1};

    while (true) {
        // find the open cell with the smallest f = g + h (the "open set" scan)
        int bestF = INT_MAX, x = -1, y = -1;
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                if (!closed[i][j] && gScore[i][j] != INT_MAX) {
                    int f = gScore[i][j] + heuristic(i, j, destX, destY);
                    if (f < bestF) {
                        bestF = f;
                        x = i;
                        y = j;
                    }
                }
            }
        }

        // nothing left to expand and we never reached the destination - it's unreachable
        if (x == -1) {
            cout << "No path found" << endl;
            return;
        }

        if (x == destX && y == destY) {
            printPath(parentX, parentY, x, y, srcX, srcY);
            cout << endl << "Total cost: " << gScore[x][y] << endl;
            return;
        }

        closed[x][y] = true;

        // relax all four neighbors - every step costs 1 since the grid is uniform
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (isValid(nx, ny, grid) && !closed[nx][ny]) {
                int tentativeG = gScore[x][y] + 1;
                if (tentativeG < gScore[nx][ny]) {
                    gScore[nx][ny] = tentativeG;
                    parentX[nx][ny] = x;
                    parentY[nx][ny] = y;
                }
            }
        }
    }
}

int main() {
    vector<vector<int>> grid = {
        {0, 0, 0, 0, 1},
        {1, 1, 0, 1, 0},
        {0, 0, 0, 0, 0},
        {0, 1, 1, 1, 0},
        {0, 0, 0, 0, 0}
    };

    aStar(grid, 0, 0, 4, 4);
    return 0;
}
