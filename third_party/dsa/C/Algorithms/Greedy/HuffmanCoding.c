// Huffman Coding - builds an optimal prefix-free binary code so
// frequent characters get shorter bit strings. Greedy idea: repeatedly
// merge the two least-frequent nodes into a new parent; because those
// two are the cheapest possible pair, they end up deepest in the tree,
// which is exactly what you want for minimizing expected code length.
// O(n log n) using a min-heap for the repeated extract-min/insert.
#include <stdio.h>
#include <stdlib.h>

#define MAX_CHARS 256

struct Node {
  char ch;
  int freq;
  struct Node *left, *right;  // NULL/NULL means this is a leaf (real character)
};

// binary heap stored as a flat array, standard trick:
// parent of i is (i-1)/2, children are 2i+1 and 2i+2
struct MinHeap {
  int size;
  struct Node *nodes[MAX_CHARS];
};

struct Node *createNode(char ch, int freq, struct Node *left, struct Node *right) {
  struct Node *node = (struct Node *)malloc(sizeof(struct Node));
  node->ch = ch;
  node->freq = freq;
  node->left = left;
  node->right = right;
  return node;
}

void swapNodes(struct Node **a, struct Node **b) {
  struct Node *temp = *a;
  *a = *b;
  *b = temp;
}

// sift a node down until both children are >= it - restores heap
// order after we swap the root out during extractMin
void heapifyDown(struct MinHeap *heap, int idx) {
  int smallest = idx;
  int left = 2 * idx + 1;
  int right = 2 * idx + 2;

  if (left < heap->size && heap->nodes[left]->freq < heap->nodes[smallest]->freq)
    smallest = left;
  if (right < heap->size && heap->nodes[right]->freq < heap->nodes[smallest]->freq)
    smallest = right;

  if (smallest != idx) {
    swapNodes(&heap->nodes[idx], &heap->nodes[smallest]);
    heapifyDown(heap, smallest);
  }
}

// bubble a freshly inserted node up until its parent is smaller or
// we hit the root
void heapifyUp(struct MinHeap *heap, int idx) {
  while (idx > 0 && heap->nodes[(idx - 1) / 2]->freq > heap->nodes[idx]->freq) {
    swapNodes(&heap->nodes[idx], &heap->nodes[(idx - 1) / 2]);
    idx = (idx - 1) / 2;
  }
}

void insertHeap(struct MinHeap *heap, struct Node *node) {
  heap->nodes[heap->size] = node;
  heap->size++;
  heapifyUp(heap, heap->size - 1);
}

// pull the lowest-frequency node out, then plug the last element into
// the hole and sift it down - the usual array-heap removal trick
struct Node *extractMin(struct MinHeap *heap) {
  struct Node *min = heap->nodes[0];
  heap->nodes[0] = heap->nodes[heap->size - 1];
  heap->size--;
  heapifyDown(heap, 0);
  return min;
}

// walk root to leaf, left = 0, right = 1 - the path to each leaf
// *is* that character's Huffman code
void printCodes(struct Node *root, int code[], int depth) {
  if (root->left == NULL && root->right == NULL) {
    printf("%c: ", root->ch);
    if (depth == 0)
      printf("0");  // a tree with one letter still gives it one bit
    for (int i = 0; i < depth; i++)
      printf("%d", code[i]);
    printf("\n");
    return;
  }

  code[depth] = 0;
  printCodes(root->left, code, depth + 1);
  code[depth] = 1;
  printCodes(root->right, code, depth + 1);
}

// frees the tree bottom-up: children before their parent
void freeTree(struct Node *root) {
  if (root == NULL)
    return;
  freeTree(root->left);
  freeTree(root->right);
  free(root);
}

void huffmanCoding(char chars[], int freq[], int n) {
  if (n <= 0)
    return;

  struct MinHeap heap;
  heap.size = 0;

  // start with one leaf per character
  for (int i = 0; i < n; i++)
    insertHeap(&heap, createNode(chars[i], freq[i], NULL, NULL));

  // repeatedly merge the two cheapest nodes into a combined parent -
  // this is the actual greedy step, and it's what makes rare
  // characters end up furthest from the root (longest codes)
  while (heap.size > 1) {
    struct Node *left = extractMin(&heap);
    struct Node *right = extractMin(&heap);
    struct Node *merged = createNode('$', left->freq + right->freq, left, right);
    insertHeap(&heap, merged);
  }

  struct Node *root = extractMin(&heap);
  int code[MAX_CHARS];
  printCodes(root, code, 0);
  freeTree(root);
}

int main() {
  char chars[] = {'a', 'b', 'c', 'd', 'e', 'f'};
  int freq[] = {5, 9, 12, 13, 16, 45};
  int n = sizeof(chars) / sizeof(chars[0]);

  huffmanCoding(chars, freq, n);
  return 0;
}
