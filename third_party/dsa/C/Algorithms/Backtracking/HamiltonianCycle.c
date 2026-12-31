// Hamiltonian Cycle via backtracking: find a path that visits every
// vertex exactly once and loops back to the start. We always start
// from vertex 0 (fixing the starting point doesn't lose any cycles,
// just avoids checking rotations of the same one) and try extending
// the path one vertex at a time, backing off whenever we paint
// ourselves into a corner.
#include <stdio.h>

#define V 5

// candidate v can be added at path[pos] if there's an edge from the
// previous vertex to it and it hasn't already been used
int isSafe(int v, int graph[][V], int path[], int pos) {
  if (!graph[path[pos - 1]][v]) {
    return 0;
  }

  for (int i = 0; i < pos; i++) {
    if (path[i] == v) {
      return 0;
    }
  }

  return 1;
}

int hamCycle(int graph[][V], int path[], int pos) {
  if (pos == V) {
    // all vertices placed - cycle only completes if the last one
    // connects back to where we started. It takes 3 vertices or more: with
    // 2, the way back is the edge just taken (0 1 0), and 1 has no way round
    return V >= 3 && graph[path[pos - 1]][path[0]];
  }

  // start loop at 1 since path[0] is fixed to vertex 0
  for (int v = 1; v < V; v++) {
    if (isSafe(v, graph, path, pos)) {
      path[pos] = v;

      if (hamCycle(graph, path, pos + 1)) {
        return 1;
      }

      path[pos] = -1;  // dead end, undo and let the loop try the next vertex
    }
  }

  return 0;
}

void printSolution(int path[]) {
  for (int i = 0; i < V; i++) {
    printf("%d ", path[i]);
  }
  printf("%d\n", path[0]);
}

int main() {
  int graph[V][V] = {
    {0, 1, 0, 1, 0},
    {1, 0, 1, 1, 1},
    {0, 1, 0, 0, 1},
    {1, 1, 0, 0, 1},
    {0, 1, 1, 1, 0}
  };

  int path[V];
  for (int i = 0; i < V; i++) {
    path[i] = -1;
  }
  path[0] = 0;

  if (hamCycle(graph, path, 1)) {
    printSolution(path);
  } else {
    printf("No Hamiltonian cycle exists\n");
  }

  return 0;
}
