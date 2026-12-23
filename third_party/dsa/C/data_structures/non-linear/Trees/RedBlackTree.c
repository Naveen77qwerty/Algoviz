// Red-black tree - a self-balancing BST that keeps itself roughly
// balanced through a set of coloring rules instead of tracking exact
// heights like an AVL tree: root is black, red nodes can't have red
// children, and every path from a node to its descendant NULLs passes
// through the same number of black nodes. Those rules cap the height at
// 2*log(n+1), so search/insert/delete stay O(log n) even in the worst
// case, with fewer rotations on average than an AVL tree (at the cost
// of being slightly less tightly balanced).
//
// This implementation uses a single shared sentinel "nil" node instead
// of NULL for every leaf/missing-child slot - that way every real node
// can safely read nil->color (always BLACK) without a NULL check, which
// simplifies the fixup logic a lot.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum Color { RED, BLACK };

struct Node {
  int data;
  enum Color color;
  struct Node *left, *right, *parent;
};

struct RBTree {
  struct Node *root;
  struct Node *nil;  // shared sentinel standing in for every NULL leaf
};

struct RBTree *createTree() {
  struct RBTree *tree = (struct RBTree *)malloc(sizeof(struct RBTree));
  struct Node *nil = (struct Node *)malloc(sizeof(struct Node));
  nil->color = BLACK;
  nil->left = nil->right = nil->parent = nil;
  tree->nil = nil;
  tree->root = nil;
  return tree;
}

// brand new nodes always start RED - inserting a black node would
// change the black-height on that path and force a fixup no matter
// what, whereas a red node only risks breaking the "no red-red" rule,
// which is a cheaper problem to fix
struct Node *createNode(struct RBTree *tree, int data) {
  struct Node *node = (struct Node *)malloc(sizeof(struct Node));
  node->data = data;
  node->color = RED;
  node->left = node->right = node->parent = tree->nil;
  return node;
}

// standard tree rotation, same shape as the one in AVLTree.c - x drops
// down, its right child y takes its place, y's old left subtree
// becomes x's new right subtree. Doesn't touch colors itself, that's
// the fixup functions' job.
void leftRotate(struct RBTree *tree, struct Node *x) {
  struct Node *y = x->right;
  x->right = y->left;
  if (y->left != tree->nil)
    y->left->parent = x;

  y->parent = x->parent;
  if (x->parent == tree->nil)
    tree->root = y;
  else if (x == x->parent->left)
    x->parent->left = y;
  else
    x->parent->right = y;

  y->left = x;
  x->parent = y;
}

// mirror image of leftRotate
void rightRotate(struct RBTree *tree, struct Node *x) {
  struct Node *y = x->left;
  x->left = y->right;
  if (y->right != tree->nil)
    y->right->parent = x;

  y->parent = x->parent;
  if (x->parent == tree->nil)
    tree->root = y;
  else if (x == x->parent->right)
    x->parent->right = y;
  else
    x->parent->left = y;

  y->right = x;
  x->parent = y;
}

// after inserting red node z, we might have two reds in a row (z and
// its parent), which breaks the rules - this walks up fixing that.
// Three shapes depending on the uncle (parent's sibling):
//   - uncle is RED: recolor parent+uncle black, grandparent red, and
//     shove the problem up to the grandparent (may cascade further up)
//   - uncle is BLACK, z is a "zig-zag" from its grandparent: rotate z's
//     parent first to straighten the line, then fall through to...
//   - uncle is BLACK, straight line: recolor parent/grandparent and
//     rotate the grandparent - fixed for good, no more cascading
void insertFixup(struct RBTree *tree, struct Node *z) {
  while (z->parent->color == RED) {
    if (z->parent == z->parent->parent->left) {
      struct Node *uncle = z->parent->parent->right;
      if (uncle->color == RED) {
        z->parent->color = BLACK;
        uncle->color = BLACK;
        z->parent->parent->color = RED;
        z = z->parent->parent;
      } else {
        if (z == z->parent->right) {
          z = z->parent;
          leftRotate(tree, z);
        }
        z->parent->color = BLACK;
        z->parent->parent->color = RED;
        rightRotate(tree, z->parent->parent);
      }
    } else {
      // mirror of the block above, left/right swapped
      struct Node *uncle = z->parent->parent->left;
      if (uncle->color == RED) {
        z->parent->color = BLACK;
        uncle->color = BLACK;
        z->parent->parent->color = RED;
        z = z->parent->parent;
      } else {
        if (z == z->parent->left) {
          z = z->parent;
          rightRotate(tree, z);
        }
        z->parent->color = BLACK;
        z->parent->parent->color = RED;
        leftRotate(tree, z->parent->parent);
      }
    }
  }
  // root is always black regardless of what the loop above did
  tree->root->color = BLACK;
}

// plain BST-style insert (walk down comparing, drop in at the first
// nil slot) followed by the color fixup - duplicates are silently
// dropped rather than inserted anywhere
void insert(struct RBTree *tree, int data) {
  struct Node *z = createNode(tree, data);
  struct Node *y = tree->nil;
  struct Node *x = tree->root;

  while (x != tree->nil) {
    y = x;
    if (z->data < x->data)
      x = x->left;
    else if (z->data > x->data)
      x = x->right;
    else {
      free(z);
      return;
    }
  }

  z->parent = y;
  if (y == tree->nil)
    tree->root = z;
  else if (z->data < y->data)
    y->left = z;
  else
    y->right = z;

  insertFixup(tree, z);
}

// swaps the subtree rooted at u for the one rooted at v by rewiring
// u's parent to point at v - doesn't touch v's children, callers are
// expected to fix those up separately
void transplant(struct RBTree *tree, struct Node *u, struct Node *v) {
  if (u->parent == tree->nil)
    tree->root = v;
  else if (u == u->parent->left)
    u->parent->left = v;
  else
    u->parent->right = v;
  v->parent = u->parent;
}

// leftmost node of a subtree - the smallest value in it
struct Node *minimum(struct RBTree *tree, struct Node *node) {
  while (node->left != tree->nil)
    node = node->left;
  return node;
}

// x is carrying an "extra" unit of black-height that needs to be
// pushed off onto a sibling or absorbed by a rotation - this runs
// whenever a delete removed a black node, since that would otherwise
// leave x's side of the tree with fewer black nodes on its paths than
// the other side. Four sibling shapes, same rotate-and-recolor pattern
// as insertFixup but mirrored for deletion's needs.
void deleteFixup(struct RBTree *tree, struct Node *x) {
  while (x != tree->root && x->color == BLACK) {
    if (x == x->parent->left) {
      struct Node *sibling = x->parent->right;
      if (sibling->color == RED) {
        sibling->color = BLACK;
        x->parent->color = RED;
        leftRotate(tree, x->parent);
        sibling = x->parent->right;
      }
      if (sibling->left->color == BLACK && sibling->right->color == BLACK) {
        sibling->color = RED;
        x = x->parent;
      } else {
        if (sibling->right->color == BLACK) {
          sibling->left->color = BLACK;
          sibling->color = RED;
          rightRotate(tree, sibling);
          sibling = x->parent->right;
        }
        sibling->color = x->parent->color;
        x->parent->color = BLACK;
        sibling->right->color = BLACK;
        leftRotate(tree, x->parent);
        x = tree->root;
      }
    } else {
      struct Node *sibling = x->parent->left;
      if (sibling->color == RED) {
        sibling->color = BLACK;
        x->parent->color = RED;
        rightRotate(tree, x->parent);
        sibling = x->parent->left;
      }
      if (sibling->right->color == BLACK && sibling->left->color == BLACK) {
        sibling->color = RED;
        x = x->parent;
      } else {
        if (sibling->left->color == BLACK) {
          sibling->right->color = BLACK;
          sibling->color = RED;
          leftRotate(tree, sibling);
          sibling = x->parent->left;
        }
        sibling->color = x->parent->color;
        x->parent->color = BLACK;
        sibling->left->color = BLACK;
        rightRotate(tree, x->parent);
        x = tree->root;
      }
    }
  }
  x->color = BLACK;
}

// ordinary BST search - relies on tree->nil acting as a well-behaved
// dead end so the loop condition doesn't need a separate NULL check
struct Node *findNode(struct RBTree *tree, int key) {
  struct Node *node = tree->root;
  while (node != tree->nil && node->data != key) {
    if (key < node->data)
      node = node->left;
    else
      node = node->right;
  }
  return node == tree->nil ? NULL : node;
}

bool search(struct RBTree *tree, int key) { return findNode(tree, key) != NULL; }

// standard BST delete (same three cases as any BST: no children, one
// child, two children handled via successor) but tracked through y/x
// so we know exactly which node's color got removed and which node
// took its structural place - if a BLACK node was removed, calling
// deleteFixup on x is what repairs the black-height violation it left behind
void deleteKey(struct RBTree *tree, int key) {
  struct Node *z = findNode(tree, key);
  if (z == NULL) {
    printf("Key %d not found\n", key);
    return;
  }

  struct Node *y = z;
  struct Node *x;
  enum Color yOriginalColor = y->color;

  if (z->left == tree->nil) {
    x = z->right;
    transplant(tree, z, z->right);
  } else if (z->right == tree->nil) {
    x = z->left;
    transplant(tree, z, z->left);
  } else {
    // two children: y (the successor) is what actually gets spliced
    // out of its original spot, and its value effectively replaces z's
    y = minimum(tree, z->right);
    yOriginalColor = y->color;
    x = y->right;

    if (y->parent == z) {
      x->parent = y;
    } else {
      transplant(tree, y, y->right);
      y->right = z->right;
      y->right->parent = y;
    }

    transplant(tree, z, y);
    y->left = z->left;
    y->left->parent = y;
    y->color = z->color;
  }

  free(z);
  if (yOriginalColor == BLACK)
    deleteFixup(tree, x);
}

// sorted-order traversal, doubles as a quick visual sanity check on
// the coloring since it prints each value's color alongside it
void inorder(struct RBTree *tree, struct Node *node) {
  if (node == tree->nil)
    return;
  inorder(tree, node->left);
  printf("%d(%s) ", node->data, node->color == RED ? "R" : "B");
  inorder(tree, node->right);
}

// frees every real node below `node`; the shared nil sentinel is left
// for freeTree
void freeNodes(struct RBTree *tree, struct Node *node) {
  if (node == tree->nil)
    return;
  freeNodes(tree, node->left);
  freeNodes(tree, node->right);
  free(node);
}

// frees the nodes, then the sentinel and the tree itself
void freeTree(struct RBTree *tree) {
  freeNodes(tree, tree->root);
  free(tree->nil);
  free(tree);
}
