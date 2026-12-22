// Tree Sort.
// Insert every element into a binary search tree, then read the tree out
// with an in-order traversal (left, node, right), which visits keys in
// ascending order. Equal keys go to the right subtree, so equal elements
// keep their original relative order (stable).
// Average O(n log n); O(n^2) if the input is already sorted, because the
// unbalanced tree degenerates into a linked list (an AVL/red-black tree
// as the container fixes that). O(n) extra space for the tree.
#include <iostream>
#include <vector>
using namespace std;

/** Binary search tree node. */
struct Node {
    int key;
    Node *left = nullptr, *right = nullptr;
    Node(int key) : key(key) {}
};

/**
 * Inserts a key into the BST; equal keys go right so the sort is stable.
 *
 * @param root root of the tree
 * @param key value to insert
 * @return the (possibly new) root
 */
Node *insert(Node *root, int key) {
    if (!root)
        return new Node(key);
    if (key < root->key)
        root->left = insert(root->left, key);
    else
        root->right = insert(root->right, key);  // >= goes right: keeps it stable
    return root;
}

/**
 * In-order walk that copies keys out in ascending order.
 *
 * @param root root of the tree
 * @param out destination vector
 */
void inorder(Node *root, vector<int> &out) {
    if (!root)
        return;
    inorder(root->left, out);
    out.push_back(root->key);
    inorder(root->right, out);
}

/**
 * Frees the whole tree.
 *
 * @param root root of the tree
 */
void freeTree(Node *root) {
    if (!root)
        return;
    freeTree(root->left);
    freeTree(root->right);
    delete root;
}

/**
 * Sorts by building a BST and reading it back in order. Average O(n log n),
 * worst case O(n^2).
 *
 * @param arr array to sort in place
 */
void treeSort(vector<int> &arr) {
    Node *root = nullptr;
    for (int x : arr)
        root = insert(root, x);
    arr.clear();
    inorder(root, arr);
    freeTree(root);
}

int main() {
    vector<int> arr = {50, 30, 70, 20, 40, 60, 80, 30, 10};

    cout << "Before:";
    for (int x : arr)
        cout << " " << x;

    treeSort(arr);

    cout << "\nAfter: ";
    for (int x : arr)
        cout << " " << x;
    cout << "\n";
    return 0;
}
