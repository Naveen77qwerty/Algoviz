// Morris Traversal - inorder and preorder of a binary tree in O(1) extra
// space (no recursion, no stack).
// Idea: before descending into a node's left subtree, find the node's
// inorder predecessor (the rightmost node of that left subtree) and make
// its empty right pointer point back to the current node - a temporary
// "thread". When the walk later comes back through the thread we know
// the left subtree is done, remove the thread, and move right. The tree
// ends up exactly as it started.
// O(n) time (each edge is walked at most about twice), O(1) space.
#include <stdio.h>
#include <stdlib.h>

/** Binary tree node. */
struct Node {
  int data;
  struct Node *left, *right;
};

/**
 * Allocates a tree node with no children.
 *
 * @param data value to store
 * @return the new node
 */
struct Node *newNode(int data) {
  struct Node *n = malloc(sizeof(struct Node));
  n->data = data;
  n->left = n->right = NULL;
  return n;
}

/**
 * Prints the tree inorder using temporary threads instead of a stack. Time
 * O(n), space O(1).
 *
 * @param root root of the tree (may be empty)
 */
void morrisInorder(struct Node *root) {
  struct Node *cur = root;
  while (cur) {
    if (!cur->left) {
      printf("%d ", cur->data);  // nothing on the left: visit, go right
      cur = cur->right;
    } else {
      struct Node *pred = cur->left;
      while (pred->right && pred->right != cur)
        pred = pred->right;

      if (!pred->right) {  // first arrival: thread back to cur, go left
        pred->right = cur;
        cur = cur->left;
      } else {  // second arrival: left side finished, unthread and visit
        pred->right = NULL;
        printf("%d ", cur->data);
        cur = cur->right;
      }
    }
  }
}

/**
 * Prints the tree preorder using temporary threads instead of a stack. Time
 * O(n), space O(1).
 * same walk, but a node is visited on the FIRST arrival (before its left
 * subtree)
 *
 * @param root root of the tree (may be empty)
 */
void morrisPreorder(struct Node *root) {
  struct Node *cur = root;
  while (cur) {
    if (!cur->left) {
      printf("%d ", cur->data);
      cur = cur->right;
    } else {
      struct Node *pred = cur->left;
      while (pred->right && pred->right != cur)
        pred = pred->right;

      if (!pred->right) {
        printf("%d ", cur->data);
        pred->right = cur;
        cur = cur->left;
      } else {
        pred->right = NULL;
        cur = cur->right;
      }
    }
  }
}

/**
 * Frees a whole tree (post-order).
 *
 * @param n root of the (sub)tree to free
 */
void freeTree(struct Node *n) {
  if (!n)
    return;
  freeTree(n->left);
  freeTree(n->right);
  free(n);
}

int main() {
  // Tree used below: root 1, children 2 and 3, and 2 has children 4 and 5.
  struct Node *root = newNode(1);
  root->left = newNode(2);
  root->right = newNode(3);
  root->left->left = newNode(4);
  root->left->right = newNode(5);

  printf("Morris inorder:  ");
  morrisInorder(root);
  printf("\nMorris preorder: ");
  morrisPreorder(root);
  printf("\n");

  freeTree(root);
  return 0;
}
