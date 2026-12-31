// Cycle detection in a directed graph (DFS, three colours).
// WHITE = not seen, GRAY = on the current DFS path, BLACK = fully done.
// Reaching a GRAY vertex means we found a path back to something we are
// still in the middle of exploring - that's a cycle. Reaching a BLACK
// vertex is harmless (it was fully explored and led nowhere back to us).
// A plain "visited" flag isn't enough: in a directed graph two paths can
// legitimately reach the same vertex (a diamond) without any cycle.
// O(V + E).
#include <stdio.h>

#define MAX_V 20
enum { WHITE, GRAY, BLACK };

int adj[MAX_V][MAX_V];
int color[MAX_V];
int V;

/**
 * Adds a directed edge from u to v.
 *
 * @param u source vertex
 * @param v destination vertex
 */
void addEdge(int u, int v) {
  if (u < 0 || v < 0 || u >= V || v >= V || u >= MAX_V || v >= MAX_V) {
    printf("Vertex out of range\n");
    return;
  }
  adj[u][v] = 1; }

/**
 * DFS from u using white/gray/black colouring; a gray neighbour means a
 * cycle.
 *
 * @param u vertex to explore
 * @return true if a cycle is reachable from u
 */
int hasCycleFrom(int u) {
  color[u] = GRAY;
  for (int v = 0; v < V; v++) {
    if (!adj[u][v])
      continue;
    if (color[v] == GRAY)
      return 1;
    if (color[v] == WHITE && hasCycleFrom(v))
      return 1;
  }
  color[u] = BLACK;
  return 0;
}

/**
 * Checks every vertex so that disconnected graphs are covered. Time O(V + E).
 *
 * @return true if the graph contains a directed cycle
 */
int hasCycle() {
  for (int i = 0; i < V; i++)
    color[i] = WHITE;
  for (int i = 0; i < V; i++)
    if (color[i] == WHITE && hasCycleFrom(i))
      return 1;
  return 0;
}

int main() {
  // diamond 0->1->3, 0->2->3 plus a tail: no cycle
  V = 5;
  addEdge(0, 1);
  addEdge(0, 2);
  addEdge(1, 3);
  addEdge(2, 3);
  addEdge(3, 4);
  printf("Graph 1: %s\n", hasCycle() ? "cycle detected" : "no cycle");

  // add 4 -> 1 and we get 1 -> 3 -> 4 -> 1
  addEdge(4, 1);
  printf("Graph 2: %s\n", hasCycle() ? "cycle detected" : "no cycle");
  return 0;
}
