// Self-balancing BST. Plain BSTs can degrade into a linked list if you
// insert sorted data (see BinarySearchTree.c), so after every insert or
// delete we check the balance factor at each ancestor and rotate if a
// subtree got more than one level lopsided. That keeps the height at
// O(log n) always, which is what makes insert/delete/search all O(log n)
// here instead of the O(n) worst case a plain BST can hit.
#include <stdio.h>
#include <stdlib.h>

struct Node {
  int data;
  int height;  // cached subtree height, recomputed bottom-up after every change
  struct Node *left, *right;
};

struct Node *createNode(int data) {
  struct Node *node = (struct Node *)malloc(sizeof(struct Node));
  node->data = data;
  node->height = 1;
  node->left = node->right = NULL;
  return node;
}

int max(int a, int b) { return a > b ? a : b; }

int height(struct Node *node) { return node == NULL ? 0 : node->height; }

// balance factor: positive means left-heavy, negative means right-heavy.
// anything beyond +-1 is what triggers a rotation
int getBalance(struct Node *node) {
  return node == NULL ? 0 : height(node->left) - height(node->right);
}

void updateHeight(struct Node *node) {
  node->height = 1 + max(height(node->left), height(node->right));
}

// y is left-heavy - x (its left child) takes y's place, y becomes x's
// right child, and x's old right subtree (t2) hangs off y's left since
// everything in t2 is bigger than y's old left side but smaller than y
struct Node *rotateRight(struct Node *y) {
  struct Node *x = y->left;
  struct Node *t2 = x->right;

  x->right = y;
  y->left = t2;

  updateHeight(y);  // y is now lower in the tree, fix its height first
  updateHeight(x);
  return x;
}

// mirror image of rotateRight for the right-heavy case
struct Node *rotateLeft(struct Node *x) {
  struct Node *y = x->right;
  struct Node *t2 = y->left;

  y->left = x;
  x->right = t2;

  updateHeight(x);
  updateHeight(y);
  return y;
}

// figures out which of the four imbalance shapes we're in (left-left,
// left-right, right-right, right-left) and applies either one rotation
// or two. The "zig-zag" cases (left-right / right-left) need a rotation
// on the child first to turn them into a straight line before the
// final rotation on node actually fixes the balance.
struct Node *rebalance(struct Node *node) {
  updateHeight(node);
  int balance = getBalance(node);

  if (balance > 1 && getBalance(node->left) >= 0)
    return rotateRight(node);

  if (balance > 1 && getBalance(node->left) < 0) {
    node->left = rotateLeft(node->left);
    return rotateRight(node);
  }

  if (balance < -1 && getBalance(node->right) <= 0)
    return rotateLeft(node);

  if (balance < -1 && getBalance(node->right) > 0) {
    node->right = rotateRight(node->right);
    return rotateLeft(node);
  }

  return node;
}

// standard BST insert on the way down, then rebalance on the way back
// up - every ancestor on the path gets a chance to fix itself, which is
// how the whole tree stays balanced after just one insert
struct Node *insert(struct Node *node, int data) {
  if (node == NULL)
    return createNode(data);

  if (data < node->data)
    node->left = insert(node->left, data);
  else if (data > node->data)
    node->right = insert(node->right, data);
  else
    return node;  // duplicate, nothing to do

  return rebalance(node);
}

struct Node *findMin(struct Node *node) {
  while (node != NULL && node->left != NULL)
    node = node->left;
  return node;
}

struct Node *deleteNode(struct Node *root, int key) {
  if (root == NULL)
    return NULL;

  if (key < root->data) {
    root->left = deleteNode(root->left, key);
  } else if (key > root->data) {
    root->right = deleteNode(root->right, key);
  } else {
    // found it - if it has at most one child, just replace it with
    // that child (or NULL if it's a leaf)
    if (root->left == NULL || root->right == NULL) {
      struct Node *temp = root->left ? root->left : root->right;
      free(root);
      return temp;
    }

    // two children: swap in the inorder successor's value (smallest
    // in the right subtree) then delete that successor from where it
    // actually lived, which is guaranteed to be a simpler case
    struct Node *successor = findMin(root->right);
    root->data = successor->data;
    root->right = deleteNode(root->right, successor->data);
  }

  // same idea as insert - rebalance every ancestor on the way back up
  return rebalance(root);
}

struct Node *search(struct Node *root, int key) {
  if (root == NULL || root->data == key)
    return root;

  if (key < root->data)
    return search(root->left, key);
  return search(root->right, key);
}

void inorder(struct Node *root) {
  if (root == NULL)
    return;
  inorder(root->left);
  printf("%d ", root->data);
  inorder(root->right);
}

void preorder(struct Node *root) {
  if (root == NULL)
    return;
  printf("%d ", root->data);
  preorder(root->left);
  preorder(root->right);
}

// frees the tree, children before their parent
void freeTree(struct Node *root) {
  if (root == NULL)
    return;
  freeTree(root->left);
  freeTree(root->right);
  free(root);
}
