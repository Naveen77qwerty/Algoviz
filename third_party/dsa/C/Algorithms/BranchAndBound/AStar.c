// A* pathfinding on a grid with 4-directional movement and uniform
// step cost. gScore is the actual cost from the source, heuristic is
// an admissible estimate of what's left to the destination (Manhattan
// distance works here since we can't move diagonally), and f = g + h
// is what decides which cell to expand next. This implementation scans
// the whole grid each iteration to find the lowest f instead of using
// a proper priority queue/open-set, so it's O(ROWS*COLS) per step
// rather than the usual O(log n) - fine for a small demo grid.
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define ROWS 5
#define COLS 5

// Manhattan distance - admissible as long as movement is only up/down/left/right
int heuristic(int x, int y, int destX, int destY) {
  return abs(x - destX) + abs(y - destY);
}

// in bounds and not a wall (grid value 0 = walkable, 1 = blocked)
bool isValid(int x, int y, int grid[ROWS][COLS]) {
  return x >= 0 && x < ROWS && y >= 0 && y < COLS && grid[x][y] == 0;
}

// walks the parent pointers back to the source, printing on the way
// back out of the recursion so the path comes out in source-to-dest order
void printPath(int parentX[ROWS][COLS], int parentY[ROWS][COLS], int x, int y, int srcX, int srcY) {
  if (x == srcX && y == srcY) {
    printf("(%d, %d) ", x, y);
    return;
  }
  printPath(parentX, parentY, parentX[x][y], parentY[x][y], srcX, srcY);
  printf("(%d, %d) ", x, y);
}

void aStar(int grid[ROWS][COLS], int srcX, int srcY, int destX, int destY) {
  // a start in a wall (or off the grid) has no way out: without this the
  // search set its gScore to 0 and walked out of the wall all the same
  if (!isValid(srcX, srcY, grid)) {
    printf("No path found\n");
    return;
  }

  bool closed[ROWS][COLS] = {false};  // cells we've already finalized
  int gScore[ROWS][COLS];
  int parentX[ROWS][COLS], parentY[ROWS][COLS];

  // everything starts "unreachable" until we discover a path to it
  for (int i = 0; i < ROWS; i++)
    for (int j = 0; j < COLS; j++)
      gScore[i][j] = INT_MAX;

  gScore[srcX][srcY] = 0;
  parentX[srcX][srcY] = srcX;
  parentY[srcX][srcY] = srcY;

  // the four cardinal directions, paired up by index
  int dx[] = {-1, 1, 0, 0};
  int dy[] = {0, 0, -1, 1};

  while (true) {
    // find the open cell with the smallest f = g + h (the "open set" scan)
    int bestF = INT_MAX, x = -1, y = -1;
    for (int i = 0; i < ROWS; i++) {
      for (int j = 0; j < COLS; j++) {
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

    // nothing left to expand and we never hit the destination - it's unreachable
    if (x == -1) {
      printf("No path found\n");
      return;
    }

    if (x == destX && y == destY) {
      printPath(parentX, parentY, x, y, srcX, srcY);
      printf("\nTotal cost: %d\n", gScore[x][y]);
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
  int grid[ROWS][COLS] = {
      {0, 0, 0, 0, 1},
      {1, 1, 0, 1, 0},
      {0, 0, 0, 0, 0},
      {0, 1, 1, 1, 0},
      {0, 0, 0, 0, 0}
  };

  aStar(grid, 0, 0, 4, 4);
  return 0;
}
