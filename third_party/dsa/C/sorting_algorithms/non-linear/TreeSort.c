// Tree Sort.
// Insert every element into a binary search tree, then read the tree out
// with an in-order traversal (left, node, right), which visits keys in
// ascending order. Equal keys go to the right subtree, so equal elements
// keep their original relative order (stable).
// Average O(n log n); O(n^2) if the input is already sorted, because the
// unbalanced tree degenerates into a linked list (an AVL/red-black tree
// as the container fixes that). O(n) extra space for the tree.
#include <stdio.h>
#include <stdlib.h>

/** Binary search tree node. */
struct Node {
  int key;
  struct Node *left, *right;
};

/**
 * Inserts a key into the BST; equal keys go right so the sort is stable.
 *
 * @param root root of the tree
 * @param key value to insert
 * @return the (possibly new) root
 */
struct Node *insert(struct Node *root, int key) {
  if (!root) {
    struct Node *n = malloc(sizeof(struct Node));
    n->key = key;
    n->left = n->right = NULL;
    return n;
  }
  if (key < root->key)
    root->left = insert(root->left, key);
  else
    root->right = insert(root->right, key);  // >= goes right: keeps it stable
  return root;
}

/**
 * In-order walk that copies keys out in ascending order.
 * writes keys back into arr in sorted order; returns the next free index
 *
 * @param root root of the tree
 * @param arr destination array
 * @param idx next free slot in arr
 * @return next free slot in arr
 */
int inorder(struct Node *root, int arr[], int idx) {
  if (!root)
    return idx;
  idx = inorder(root->left, arr, idx);
  arr[idx++] = root->key;
  return inorder(root->right, arr, idx);
}

/**
 * Frees the whole tree.
 *
 * @param root root of the tree
 */
void freeTree(struct Node *root) {
  if (!root)
    return;
  freeTree(root->left);
  freeTree(root->right);
  free(root);
}

/**
 * Sorts by building a BST and reading it back in order. Average O(n log n),
 * worst case O(n^2).
 *
 * @param arr array to sort in place
 * @param size number of elements
 */
void treeSort(int arr[], int size) {
  struct Node *root = NULL;
  for (int i = 0; i < size; i++)
    root = insert(root, arr[i]);
  inorder(root, arr, 0);
  freeTree(root);
}

int main() {
  int arr[] = {50, 30, 70, 20, 40, 60, 80, 30, 10};
  int size = sizeof(arr) / sizeof(arr[0]);

  printf("Before:");
  for (int i = 0; i < size; i++)
    printf(" %d", arr[i]);

  treeSort(arr, size);

  printf("\nAfter: ");
  for (int i = 0; i < size; i++)
    printf(" %d", arr[i]);
  printf("\n");
  return 0;
}
