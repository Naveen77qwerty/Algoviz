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
#include <algorithm>
#include <iostream>
#include <vector>

using namespace std;

struct TreeNode {
    int data;
    TreeNode *left;
    TreeNode *right;

    TreeNode(int val) : data(val), left(nullptr), right(nullptr) {}
};

// In-order: Left -> Root -> Right
void inOrder(TreeNode *root) {
    if (!root) return;
    inOrder(root->left);
    cout << root->data << " ";
    inOrder(root->right);
}

// Pre-order: Root -> Left -> Right
void preOrder(TreeNode *root) {
    if (!root) return;
    cout << root->data << " ";
    preOrder(root->left);
    preOrder(root->right);
}

// Post-order: Left -> Right -> Root
void postOrder(TreeNode *root) {
    if (!root) return;
    postOrder(root->left);
    postOrder(root->right);
    cout << root->data << " ";
}

// Tree Height
int treeHeight(TreeNode *root) {
    if (!root) return 0;
    return 1 + max(treeHeight(root->left), treeHeight(root->right));
}

// Helper: prints nodes at level d (1-indexed)
void printCurrentLevel(TreeNode *root, int level) {
    if (!root) return;
    if (level == 1) {
        cout << root->data << " ";
    } else if (level > 1) {
        printCurrentLevel(root->left, level - 1);
        printCurrentLevel(root->right, level - 1);
    }
}

// Recursive Level-order Traversal
void levelOrderRecursive(TreeNode *root) {
    int h = treeHeight(root);
    for (int i = 1; i <= h; i++) {
        printCurrentLevel(root, i);
    }
}

// Collects into vectors (convenient for testing and functional code)
void collectInOrder(TreeNode *root, vector<int> &out) {
    if (!root) return;
    collectInOrder(root->left, out);
    out.push_back(root->data);
    collectInOrder(root->right, out);
}

void collectPreOrder(TreeNode *root, vector<int> &out) {
    if (!root) return;
    out.push_back(root->data);
    collectPreOrder(root->left, out);
    collectPreOrder(root->right, out);
}

void collectPostOrder(TreeNode *root, vector<int> &out) {
    if (!root) return;
    collectPostOrder(root->left, out);
    collectPostOrder(root->right, out);
    out.push_back(root->data);
}

// Deletes tree nodes post-order
void freeTree(TreeNode *root) {
    if (!root) return;
    freeTree(root->left);
    freeTree(root->right);
    delete root;
}

int main() {
    cout << "====================================================\n";
    cout << "  Recursive Binary Tree Traversal (C++ Implementation)\n";
    cout << "====================================================\n\n";

    /*
    Sample Tree Structure:
              1
            /   \
           2     3
          / \   / \
         4   5 6   7
    */
    TreeNode *root = new TreeNode(1);
    root->left = new TreeNode(2);
    root->right = new TreeNode(3);
    root->left->left = new TreeNode(4);
    root->left->right = new TreeNode(5);
    root->right->left = new TreeNode(6);
    root->right->right = new TreeNode(7);

    cout << "Tree Structure:\n";
    cout << "         1         \n";
    cout << "       /   \\       \n";
    cout << "      2     3      \n";
    cout << "     / \\   / \\     \n";
    cout << "    4   5 6   7    \n\n";

    cout << "Pre-order Traversal   (Root, Left, Right) : ";
    preOrder(root);
    cout << "\n";

    cout << "In-order Traversal    (Left, Root, Right) : ";
    inOrder(root);
    cout << "\n";

    cout << "Post-order Traversal  (Left, Right, Root) : ";
    postOrder(root);
    cout << "\n";

    cout << "Level-order Traversal (Breadth/Depth-wise): ";
    levelOrderRecursive(root);
    cout << "\n\n";

    cout << "Tree Height: " << treeHeight(root) << "\n";

    freeTree(root);
    cout << "Memory freed successfully.\n";
    return 0;
}
