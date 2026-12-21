// M-Coloring problem: try to color every vertex of the graph with at
// most m colors so that no two adjacent vertices share a color. Classic
// backtracking - pick a color for a vertex, recurse, and if things go
// bad later, undo and try the next color. Worst case is exponential
// (m^V), but pruning on adjacency keeps it fast in practice for small graphs.
#include <stdio.h>

#define V 4

// checks color c isn't already used by any neighbor of vertex v
int isSafe(int v, int graph[][V], int color[], int c) {
  for (int i = 0; i < V; i++) {
    if (graph[v][i] && color[i] == c) {
      return 0;
    }
  }

  return 1;
}

// tries to color vertices one at a time starting from v; backtracks
// whenever a coloring leads to a dead end
int graphColoring(int graph[][V], int m, int color[], int v) {
  if (v == V) {
    return 1;  // every vertex got a valid color, we're done
  }

  for (int c = 1; c <= m; c++) {
    if (isSafe(v, graph, color, c)) {
      color[v] = c;

      if (graphColoring(graph, m, color, v + 1)) {
        return 1;
      }

      color[v] = 0;  // that choice didn't pan out, reset and try next color
    }
  }

  return 0;
}

void printSolution(int color[]) {
  for (int i = 0; i < V; i++) {
    printf("Vertex %d ---> Color %d\n", i, color[i]);
  }
}

int main() {
  int graph[V][V] = {
    {0, 1, 1, 1},
    {1, 0, 1, 0},
    {1, 1, 0, 1},
    {1, 0, 1, 0}
  };

  int m = 3;
  int color[V] = {0};

  if (graphColoring(graph, m, color, 0)) {
    printSolution(color);
  } else {
    printf("No solution exists with %d colors\n", m);
  }

  return 0;
}
