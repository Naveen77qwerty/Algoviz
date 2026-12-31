// Kosaraju's algorithm for Strongly Connected Components (SCCs).
// 1. DFS the graph, pushing each vertex on a stack when it finishes.
// 2. Reverse every edge. SCCs stay the same but the edges between
//    different SCCs now point the other way.
// 3. Pop vertices off the stack; each DFS on the reversed graph from an
//    unvisited vertex reaches exactly that vertex's SCC and nothing else.
// O(V + E), two DFS passes.
#include <stdio.h>

#define MAX_V 20

int adj[MAX_V][MAX_V];
int V;

int visited[MAX_V];
int order[MAX_V], orderCount = 0;  // vertices by finish time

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
 * First pass: DFS that records vertices in order of finishing time.
 *
 * @param u vertex to explore
 */
void fillOrder(int u) {
  visited[u] = 1;
  for (int v = 0; v < V; v++)
    if (adj[u][v] && !visited[v])
      fillOrder(v);
  order[orderCount++] = u;  // finished: everything reachable is done
}

/**
 * Second pass: DFS over the reversed graph, printing the vertices of one SCC.
 * same walk, but along reversed edges (adj[v][u] instead of adj[u][v])
 *
 * @param u vertex to explore
 */
void collect(int u) {
  visited[u] = 1;
  printf(" %d", u);
  for (int v = 0; v < V; v++)
    if (adj[v][u] && !visited[v])
      collect(v);
}

int main() {
  V = 8;
  addEdge(0, 1);
  addEdge(1, 2);
  addEdge(2, 0);
  addEdge(2, 3);
  addEdge(3, 4);
  addEdge(4, 5);
  addEdge(5, 3);
  addEdge(6, 5);
  addEdge(6, 7);
  addEdge(7, 6);

  for (int i = 0; i < V; i++)
    if (!visited[i])
      fillOrder(i);

  for (int i = 0; i < V; i++)
    visited[i] = 0;

  int sccCount = 0;
  for (int i = V - 1; i >= 0; i--) {
    int u = order[i];  // latest finisher first
    if (!visited[u]) {
      printf("SCC %d:", ++sccCount);
      collect(u);
      printf("\n");
    }
  }
  return 0;
}
