// Depth-First Search on a graph stored as an adjacency list, done
// iteratively with an explicit stack instead of recursion - avoids
// growing the call stack on graphs deep enough to risk overflow.
// Same O(V + E) as the recursive version, just a different mechanism
// for remembering where to backtrack to.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "../../data_structures/non-linear/Graphs/AdjacencyListGraph.c"

void DFS(struct Graph *graph, int start) {
  bool visited[MAX_VERTICES] = {false};
  int stack[MAX_VERTICES];
  int stackTop = 0;

  stack[stackTop++] = start;

  while (stackTop > 0) {
    int vertex = stack[--stackTop];

    // a vertex can be pushed more than once before it's popped, so only
    // act on the first time it comes off the stack
    if (visited[vertex])
      continue;
    visited[vertex] = true;
    printf("%d ", vertex);

    struct AdjNode *temp = graph->adjLists[vertex];
    while (temp != NULL) {
      if (!visited[temp->vertex])
        stack[stackTop++] = temp->vertex;
      temp = temp->next;
    }
  }
  printf("\n");
}

int main() {
  struct Graph *graph = createGraph(5);
  addEdge(graph, 0, 1);
  addEdge(graph, 0, 2);
  addEdge(graph, 1, 3);
  addEdge(graph, 2, 4);

  DFS(graph, 0);
  freeGraph(graph);
  return 0;
}
