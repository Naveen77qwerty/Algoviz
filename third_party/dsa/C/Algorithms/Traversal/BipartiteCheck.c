// Bipartite graph detection (BFS two-colouring).
// A graph is bipartite if its vertices can be split into two sets with
// every edge going between the sets - equivalently, it can be 2-coloured,
// equivalently it has no odd-length cycle. BFS colours each vertex the
// opposite of the one that discovered it; if an edge ever joins two
// vertices of the same colour, the graph isn't bipartite.
// Runs from every unvisited vertex so disconnected graphs work.
// O(V + E).
#include <stdio.h>

#define MAX_V 20

int adj[MAX_V][MAX_V];
int color[MAX_V];  // -1 = uncoloured, otherwise 0 or 1
int V;

/**
 * Adds an undirected edge between u and v.
 *
 * @param u one endpoint
 * @param v the other endpoint
 */
void addEdge(int u, int v) {
  if (u < 0 || v < 0 || u >= V || v >= V || u >= MAX_V || v >= MAX_V) {
    printf("Vertex out of range\n");
    return;
  }

  adj[u][v] = 1;
  adj[v][u] = 1;
}

/**
 * Two-colours the graph with BFS from every unvisited vertex. Time O(V + E).
 *
 * @return true if the graph is bipartite
 */
int isBipartite() {
  for (int i = 0; i < V; i++)
    color[i] = -1;

  for (int s = 0; s < V; s++) {
    if (color[s] != -1)
      continue;

    int queue[MAX_V], front = 0, back = 0;
    color[s] = 0;
    queue[back++] = s;

    while (front < back) {
      int u = queue[front++];
      for (int v = 0; v < V; v++) {
        if (!adj[u][v])
          continue;
        if (color[v] == -1) {
          color[v] = 1 - color[u];
          queue[back++] = v;
        } else if (color[v] == color[u]) {
          return 0;
        }
      }
    }
  }
  return 1;
}

int main() {
  // 4-cycle 0-1-2-3: even cycle, so bipartite
  V = 4;
  addEdge(0, 1);
  addEdge(1, 2);
  addEdge(2, 3);
  addEdge(3, 0);
  printf("4-cycle: %s\n", isBipartite() ? "bipartite" : "not bipartite");
  if (isBipartite()) {
    for (int i = 0; i < V; i++)
      printf("  vertex %d -> set %d\n", i, color[i]);
  }

  // triangle: odd cycle, never bipartite
  for (int i = 0; i < MAX_V; i++)
    for (int j = 0; j < MAX_V; j++)
      adj[i][j] = 0;
  V = 3;
  addEdge(0, 1);
  addEdge(1, 2);
  addEdge(2, 0);
  printf("Triangle: %s\n", isBipartite() ? "bipartite" : "not bipartite");
  return 0;
}
