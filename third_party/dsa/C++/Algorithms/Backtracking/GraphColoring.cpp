// M-Coloring problem: try to color every vertex of a graph with at most
// m colors so no two adjacent vertices share a color. Brute force would
// be m^V, but backtracking bails out the moment a partial coloring can't
// possibly work, which in practice prunes most of that tree away.
#include <iostream>
#include <vector>
using namespace std;

int V = 4;

// a color c is safe for vertex v only if none of its already-colored
// neighbors happen to have grabbed the same color
bool isSafe(int v, vector<vector<int>> &graph, vector<int> &color, int c) {
  for (int i = 0; i < V; i++) {
    if (graph[v][i] && color[i] == c) {
      return false;
    }
  }

  return true;
}

// colors vertices one at a time (0, 1, 2, ...), backtracking to try a
// different color whenever the current vertex runs out of safe options
bool graphColoring(vector<vector<int>> &graph, int m, vector<int> &color, int v) {
  if (v == V) {
    return true;  // every vertex got a color without conflicts
  }

  for (int c = 1; c <= m; c++) {
    if (isSafe(v, graph, color, c)) {
      color[v] = c;

      if (graphColoring(graph, m, color, v + 1)) {
        return true;
      }

      color[v] = 0;  // that choice didn't lead anywhere, undo and try next color
    }
  }

  return false;
}

void printSolution(vector<int> &color) {
  for (int i = 0; i < V; i++) {
    cout << "Vertex " << i << " ---> Color " << color[i] << endl;
  }
}

int main() {
  vector<vector<int>> graph = {
    {0, 1, 1, 1},
    {1, 0, 1, 0},
    {1, 1, 0, 1},
    {1, 0, 1, 0}
  };

  int m = 3;
  vector<int> color(V, 0);

  if (graphColoring(graph, m, color, 0)) {
    printSolution(color);
  } else {
    cout << "No solution exists with " << m << " colors" << endl;
  }

  return 0;
}
