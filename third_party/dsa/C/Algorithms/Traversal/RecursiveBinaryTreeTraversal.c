// Recursive Binary Tree Traversals (Dedicated File)
//
// Tree traversals visit every node in a binary tree exactly once.
// In the recursive approach, the call stack implicitly tracks the path
// of execution, backtracking naturally to ancestors when subtrees finish.
//
// 1. In-order Traversal (Left -> Root -> Right):
//    - Recursively traverse left subtree.
//    - Visit/process the current node.
//    - Recursively traverse right subtree.
//    - Property: On a Binary Search Tree (BST), In-order produces values in
//      strictly non-decreasing sorted order.
//
// 2. Pre-order Traversal (Root -> Left -> Right):
//    - Visit/process the current node.
//    - Recursively traverse left subtree.
//    - Recursively traverse right subtree.
//    - Property: Visited first before any descendants; ideal for creating copies/clones
//      of a tree, prefix notation expressions, and serialization.
//
// 3. Post-order Traversal (Left -> Right -> Root):
//    - Recursively traverse left subtree.
//    - Recursively traverse right subtree.
//    - Visit/process the current node.
//    - Property: Leaves are visited before ancestors; ideal for bottom-up processing,
//      deallocating/freeing trees safely, calculating directory sizes, postfix notation.
//
// 4. Level-order Traversal (Recursive / DFS by depth):
//    - Computes height H of the tree, then for each level d from 1 to H,
//      recursively prints all nodes at depth d.
//
// Complexities:
// - Time Complexity:
//     - In-order, Pre-order, Post-order: O(N) since each node is visited once.
//     - Level-order (Recursive): O(N) for balanced trees, O(N^2) worst case for skewed trees.
// - Auxiliary Space Complexity:
//     - O(H) where H is tree height due to recursion call stack.
//     - Balanced Tree: O(log N). Skewed Tree: O(N).
#include <stdio.h>
#include <stdlib.h>

typedef struct TreeNode {
  int data;
  struct TreeNode *left;
  struct TreeNode *right;
} TreeNode;

// Allocates and initializes a new tree node
TreeNode *createNode(int data) {
  TreeNode *node = (TreeNode *)malloc(sizeof(TreeNode));
  if (!node) {
    perror("Failed to allocate tree node");
    exit(EXIT_FAILURE);
  }
  node->data = data;
  node->left = NULL;
  node->right = NULL;
  return node;
}

// In-order: Left -> Root -> Right
void inOrder(TreeNode *root) {
  if (root == NULL)
    return;

  inOrder(root->left);
  printf("%d ", root->data);
  inOrder(root->right);
}

// Pre-order: Root -> Left -> Right
void preOrder(TreeNode *root) {
  if (root == NULL)
    return;

  printf("%d ", root->data);
  preOrder(root->left);
  preOrder(root->right);
}

// Post-order: Left -> Right -> Root
void postOrder(TreeNode *root) {
  if (root == NULL)
    return;

  postOrder(root->left);
  postOrder(root->right);
  printf("%d ", root->data);
}

// Computes tree height (number of nodes on longest root-to-leaf path)
int treeHeight(TreeNode *root) {
  if (root == NULL)
    return 0;

  int leftH = treeHeight(root->left);
  int rightH = treeHeight(root->right);
  return (leftH > rightH ? leftH : rightH) + 1;
}

// Helper: prints all nodes at the given level (1-indexed)
void printCurrentLevel(TreeNode *root, int level) {
  if (root == NULL)
    return;

  if (level == 1) {
    printf("%d ", root->data);
  } else if (level > 1) {
    printCurrentLevel(root->left, level - 1);
    printCurrentLevel(root->right, level - 1);
  }
}

// Level-order Traversal (Recursive): Level 1, Level 2, ..., Level H
void levelOrderRecursive(TreeNode *root) {
  int h = treeHeight(root);
  for (int i = 1; i <= h; i++) {
    printCurrentLevel(root, i);
  }
}

// Frees the tree post-order (children before parent)
void freeTree(TreeNode *root) {
  if (root == NULL)
    return;

  freeTree(root->left);
  freeTree(root->right);
  free(root);
}

int main() {
  printf("====================================================\n");
  printf("  Recursive Binary Tree Traversal (C Implementation)\n");
  printf("====================================================\n\n");

  /*
  Sample Tree Structure:
            1
          /   \
         2     3
        / \   / \
       4   5 6   7
  */
  TreeNode *root = createNode(1);
  root->left = createNode(2);
  root->right = createNode(3);
  root->left->left = createNode(4);
  root->left->right = createNode(5);
  root->right->left = createNode(6);
  root->right->right = createNode(7);

  printf("Tree Structure:\n");
  printf("         1         \n");
  printf("       /   \\       \n");
  printf("      2     3      \n");
  printf("     / \\   / \\     \n");
  printf("    4   5 6   7    \n\n");

  printf("Pre-order Traversal   (Root, Left, Right) : ");
  preOrder(root);
  printf("\n");

  printf("In-order Traversal    (Left, Root, Right) : ");
  inOrder(root);
  printf("\n");

  printf("Post-order Traversal  (Left, Right, Root) : ");
  postOrder(root);
  printf("\n");

  printf("Level-order Traversal (Breadth/Depth-wise): ");
  levelOrderRecursive(root);
  printf("\n\n");

  printf("Tree Height: %d\n", treeHeight(root));

  freeTree(root);
  printf("Memory freed successfully.\n");
  return 0;
}
