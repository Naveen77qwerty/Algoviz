// Rope.
// A binary tree that stores a long string as pieces. Leaves hold short
// chunks of text; each internal node stores the "weight" = total length of
// its LEFT subtree, which is enough to navigate by index.
// Why bother: with a plain array, inserting into / splitting / joining a
// huge string copies everything (O(n)). A rope concatenates by creating
// one new node (O(1)) and splits by cutting a path (O(log n) on a
// balanced rope). Text editors use this idea for large documents.
// This demo does not rebalance, so the log n bounds assume a balanced tree.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Rope node: a leaf holds text; an internal node stores the length of its left subtree as its weight. */
struct Rope {
  struct Rope *left, *right;
  char *text;  // set only on leaves
  int weight;  // leaf: its length; internal: length of the left subtree
};

/**
 * Creates a leaf node holding a copy of the text.
 *
 * @param s text to copy
 * @param len number of characters to copy
 * @return the new leaf
 */
struct Rope *leaf(const char *s, int len) {
  struct Rope *r = calloc(1, sizeof(struct Rope));
  r->text = malloc(len + 1);
  memcpy(r->text, s, len);
  r->text[len] = '\0';
  r->weight = len;
  return r;
}

/**
 * Tells whether this node is a leaf (holds text rather than children).
 *
 * @param r the node
 * @return true for a leaf
 */
int isLeaf(struct Rope *r) { return r->text != NULL; }

/**
 * Total length of the rope.
 *
 * @param r the rope
 * @return number of characters
 */
int length(struct Rope *r) {
  if (!r)
    return 0;
  return isLeaf(r) ? r->weight : r->weight + length(r->right);
}

/**
 * Joins two ropes under a new root in O(1) (plus the length of a).
 *
 * @param a left rope
 * @param b right rope
 * @return the combined rope
 */
struct Rope *concat(struct Rope *a, struct Rope *b) {
  if (!a)
    return b;
  if (!b)
    return a;
  struct Rope *r = calloc(1, sizeof(struct Rope));
  r->left = a;
  r->right = b;
  r->weight = length(a);
  return r;
}

/**
 * Character at index i, found by walking down using the weights. O(depth).
 *
 * @param r the rope
 * @param i 0-based index
 * @return the character
 */
char charAt(struct Rope *r, int i) {
  while (!isLeaf(r)) {
    if (i < r->weight) {
      r = r->left;
    } else {
      i -= r->weight;
      r = r->right;
    }
  }
  return r->text[i];
}

/**
 * Splits the rope into [0, i) and [i, end). Either result may be empty.
 * split into [0, i) and [i, end); either side may be NULL
 *
 * @param r the rope (consumed)
 * @param i split position
 * @param outLeft receives the left part
 * @param outRight receives the right part
 */
void split(struct Rope *r, int i, struct Rope **outLeft, struct Rope **outRight) {
  if (!r) {
    *outLeft = *outRight = NULL;
  } else if (isLeaf(r)) {
    if (i <= 0) {
      *outLeft = NULL;
      *outRight = r;
    } else if (i >= r->weight) {
      *outLeft = r;
      *outRight = NULL;
    } else {
      *outLeft = leaf(r->text, i);
      *outRight = leaf(r->text + i, r->weight - i);
      free(r->text);
      free(r);
    }
  } else if (i < r->weight) {  // cut falls in the left subtree
    struct Rope *a, *b;
    split(r->left, i, &a, &b);
    *outLeft = a;
    *outRight = concat(b, r->right);
    free(r);
  } else {  // cut falls at or after the left subtree's end
    struct Rope *a, *b;
    split(r->right, i - r->weight, &a, &b);
    *outLeft = concat(r->left, a);
    *outRight = b;
    free(r);
  }
}

/**
 * Inserts text at position i by split + concat.
 *
 * @param r the rope
 * @param i position to insert at
 * @param s text to insert
 * @return the new rope
 */
struct Rope *insert(struct Rope *r, int i, const char *s) {
  struct Rope *a, *b;
  split(r, i, &a, &b);
  return concat(concat(a, leaf(s, strlen(s))), b);
}

/**
 * Removes len characters starting at i by split + concat.
 * removes [i, i+len)
 *
 * @param r the rope
 * @param i first position to remove
 * @param len number of characters to remove
 * @return the new rope
 */
struct Rope *erase(struct Rope *r, int i, int len) {
  struct Rope *a, *b, *mid, *c;
  split(r, i, &a, &b);
  split(b, len, &mid, &c);
  // discard the middle piece
  void freeRope(struct Rope *);
  freeRope(mid);
  return concat(a, c);
}

/**
 * Frees the rope.
 *
 * @param r the rope
 */
void freeRope(struct Rope *r) {
  if (!r)
    return;
  freeRope(r->left);
  freeRope(r->right);
  free(r->text);
  free(r);
}

/**
 * Prints the rope's text left to right.
 *
 * @param r the rope
 */
void print(struct Rope *r) {
  if (!r)
    return;
  if (isLeaf(r)) {
    printf("%s", r->text);
  } else {
    print(r->left);
    print(r->right);
  }
}

int main() {
  struct Rope *r = concat(leaf("Hello, ", 7), leaf("world", 5));
  printf("Rope: ");
  print(r);
  printf("\nLength: %d, char at 7: %c\n", length(r), charAt(r, 7));

  r = insert(r, 5, " there");
  printf("After insert: ");
  print(r);

  r = erase(r, 5, 6);
  printf("\nAfter erase:  ");
  print(r);
  printf("\n");

  freeRope(r);
  return 0;
}
