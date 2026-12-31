// Hamiltonian Cycle: find a path that visits every vertex exactly once
// and loops back to the start. We fix vertex 0 as the starting point
// (any cycle can be rotated to start there) and grow the path one
// vertex at a time, backtracking whenever we paint ourselves into a
// corner.
#include <iostream>
#include <vector>
using namespace std;

int V = 5;

// v can be added next if there's actually an edge from the last vertex
// on the path to v, and v isn't already sitting somewhere earlier on it
bool isSafe(int v, vector<vector<int>> &graph, vector<int> &path, int pos) {
  if (!graph[path[pos - 1]][v]) {
    return false;
  }

  for (int i = 0; i < pos; i++) {
    if (path[i] == v) {
      return false;
    }
  }

  return true;
}

// tries to extend the path to length V, then checks the closing edge
// back to the start - that's what makes it a cycle rather than just a path
bool hamCycle(vector<vector<int>> &graph, vector<int> &path, int pos) {
  if (pos == V) {
    // a cycle takes 3 vertices or more: with 2, the way back is the edge just
    // taken (0 1 0), and 1 has no way round
    return V >= 3 && graph[path[pos - 1]][path[0]];
  }

  for (int v = 1; v < V; v++) {
    if (isSafe(v, graph, path, pos)) {
      path[pos] = v;

      if (hamCycle(graph, path, pos + 1)) {
        return true;
      }

      path[pos] = -1;  // dead end, unmark and let the loop try the next vertex
    }
  }

  return false;
}

void printSolution(vector<int> &path) {
  for (int i = 0; i < V; i++) {
    cout << path[i] << " ";
  }
  cout << path[0] << endl;
}

int main() {
  vector<vector<int>> graph = {
    {0, 1, 0, 1, 0},
    {1, 0, 1, 1, 1},
    {0, 1, 0, 0, 1},
    {1, 1, 0, 0, 1},
    {0, 1, 1, 1, 0}
  };

  vector<int> path(V, -1);
  path[0] = 0;

  if (hamCycle(graph, path, 1)) {
    printSolution(path);
  } else {
    cout << "No Hamiltonian cycle exists" << endl;
  }

  return 0;
}
