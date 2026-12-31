// Cycle detection in an undirected graph, via both DFS and BFS.
// In an undirected graph every edge is seen from both ends, so simply
// meeting a visited neighbour is not a cycle - it is usually just the edge
// we came along. Track each vertex's parent: a visited neighbour that is
// NOT the parent means a second route to it, i.e. a cycle.
// Both versions are O(V + E); they loop over all vertices to cover
// disconnected graphs.
#include <stdio.h>

#define MAX_V 20

int adj[MAX_V][MAX_V];
int V;
int visited[MAX_V];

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
 * DFS that reports a cycle when it meets a visited vertex other than its
 * parent.
 *
 * @param u vertex to explore
 * @param parent vertex we arrived from (-1 for the start)
 * @return true if a cycle was found
 */
int dfsCycle(int u, int parent) {
  visited[u] = 1;
  for (int v = 0; v < V; v++) {
    if (!adj[u][v])
      continue;
    if (!visited[v]) {
      if (dfsCycle(v, u))
        return 1;
    } else if (v != parent) {
      return 1;
    }
  }
  return 0;
}

/**
 * BFS from start that reports a cycle when it meets a visited vertex other
 * than the current vertex's parent.
 *
 * @param start vertex to begin from
 * @return true if a cycle was found in this component
 */
int bfsCycle(int start) {
  int queue[MAX_V], parent[MAX_V];
  int front = 0, back = 0;

  visited[start] = 1;
  parent[start] = -1;
  queue[back++] = start;

  while (front < back) {
    int u = queue[front++];
    for (int v = 0; v < V; v++) {
      if (!adj[u][v])
        continue;
      if (!visited[v]) {
        visited[v] = 1;
        parent[v] = u;
        queue[back++] = v;
      } else if (v != parent[u]) {
        return 1;
      }
    }
  }
  return 0;
}

/**
 * Cycle check using DFS over every component. Time O(V + E).
 *
 * @return true if the graph contains a cycle
 */
int hasCycleDFS() {
  for (int i = 0; i < V; i++)
    visited[i] = 0;
  for (int i = 0; i < V; i++)
    if (!visited[i] && dfsCycle(i, -1))
      return 1;
  return 0;
}

/**
 * Cycle check using BFS over every component. Time O(V + E).
 *
 * @return true if the graph contains a cycle
 */
int hasCycleBFS() {
  for (int i = 0; i < V; i++)
    visited[i] = 0;
  for (int i = 0; i < V; i++)
    if (!visited[i] && bfsCycle(i))
      return 1;
  return 0;
}

int main() {
  // a path 0-1-2-3 and a separate edge 4-5: a forest, no cycle
  V = 6;
  addEdge(0, 1);
  addEdge(1, 2);
  addEdge(2, 3);
  addEdge(4, 5);
  printf("Forest  - DFS: %s, BFS: %s\n", hasCycleDFS() ? "cycle" : "no cycle",
         hasCycleBFS() ? "cycle" : "no cycle");

  // closing 3-0 makes the cycle 0-1-2-3
  addEdge(3, 0);
  printf("Cycle   - DFS: %s, BFS: %s\n", hasCycleDFS() ? "cycle" : "no cycle",
         hasCycleBFS() ? "cycle" : "no cycle");
  return 0;
}
