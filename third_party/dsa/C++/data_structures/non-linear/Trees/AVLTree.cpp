// Self-balancing BST - a plain BST degrades to a linked list on sorted
// input (see BinarySearchTree.cpp), so every insert/delete here checks
// the balance factor on the way back up the recursion and rotates
// whichever ancestor got more than one level lopsided. Keeps height at
// O(log n) always, so insert/delete/search stay O(log n) instead of
// risking the O(n) worst case a plain BST can hit.
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    int height;
    Node *left;
    Node *right;

    Node(int val) : data(val), height(1), left(nullptr), right(nullptr) {}
};

class AVLTree
{
private:
    Node *root;

    int height(Node *node) { return node == nullptr ? 0 : node->height; }

    // positive = left-heavy, negative = right-heavy; anything past +-1
    // is what triggers rebalance() below
    int getBalance(Node *node)
    {
        return node == nullptr ? 0 : height(node->left) - height(node->right);
    }

    void updateHeight(Node *node)
    {
        node->height = 1 + max(height(node->left), height(node->right));
    }

    // y is left-heavy: x (its left child) takes y's spot, y drops down
    // to be x's right child, and x's old right subtree hangs off y's
    // left since those values are between y's old left side and y itself
    Node *rotateRight(Node *y)
    {
        Node *x = y->left;
        Node *t2 = x->right;

        x->right = y;
        y->left = t2;

        updateHeight(y); // y is lower in the tree now, fix it before x
        updateHeight(x);
        return x;
    }

    // mirror image of rotateRight for the right-heavy case
    Node *rotateLeft(Node *x)
    {
        Node *y = x->right;
        Node *t2 = y->left;

        y->left = x;
        x->right = t2;

        updateHeight(x);
        updateHeight(y);
        return y;
    }

    // figures out which of the four imbalance shapes (LL, LR, RR, RL)
    // we're looking at. The zig-zag cases (LR/RL) need a rotation on
    // the child first to straighten things into a line before the
    // final rotation on node can actually fix the balance.
    Node *rebalance(Node *node)
    {
        updateHeight(node);
        int balance = getBalance(node);

        if (balance > 1 && getBalance(node->left) >= 0)
            return rotateRight(node);

        if (balance > 1 && getBalance(node->left) < 0)
        {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        if (balance < -1 && getBalance(node->right) <= 0)
            return rotateLeft(node);

        if (balance < -1 && getBalance(node->right) > 0)
        {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    // ordinary BST insert going down, then rebalance() on the way back
    // up gives every ancestor on the path a chance to fix itself
    Node *insert(Node *node, int data)
    {
        if (node == nullptr)
            return new Node(data);

        if (data < node->data)
            node->left = insert(node->left, data);
        else if (data > node->data)
            node->right = insert(node->right, data);
        else
            return node; // duplicate, leave the tree alone

        return rebalance(node);
    }

    Node *findMin(Node *node)
    {
        while (node != nullptr && node->left != nullptr)
            node = node->left;
        return node;
    }

    Node *deleteNode(Node *node, int key)
    {
        if (node == nullptr)
            return nullptr;

        if (key < node->data)
        {
            node->left = deleteNode(node->left, key);
        }
        else if (key > node->data)
        {
            node->right = deleteNode(node->right, key);
        }
        else
        {
            // 0 or 1 child: just splice in whichever child exists (or
            // nullptr for a leaf)
            if (node->left == nullptr || node->right == nullptr)
            {
                Node *temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }

            // 2 children: copy up the inorder successor's value, then
            // delete that successor from the right subtree where it's
            // guaranteed to have at most one child
            Node *successor = findMin(node->right);
            node->data = successor->data;
            node->right = deleteNode(node->right, successor->data);
        }

        // same trick as insert - rebalance every ancestor on the way back up
        return rebalance(node);
    }

    Node *find(Node *node, int key)
    {
        if (node == nullptr || node->data == key)
            return node;

        if (key < node->data)
            return find(node->left, key);
        return find(node->right, key);
    }

    void inorder(Node *node)
    {
        if (node == nullptr)
            return;
        inorder(node->left);
        cout << node->data << " ";
        inorder(node->right);
    }

    void preorder(Node *node)
    {
        if (node == nullptr)
            return;
        cout << node->data << " ";
        preorder(node->left);
        preorder(node->right);
    }

    void destroy(Node *node)
    {
        if (node == nullptr)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVLTree() : root(nullptr) {}

    // it owns its nodes, so a copy would free them a second time
    AVLTree(const AVLTree &) = delete;
    AVLTree &operator=(const AVLTree &) = delete;
    ~AVLTree() { destroy(root); }

    void insert(int data) { root = insert(root, data); }

    void remove(int key) { root = deleteNode(root, key); }

    bool search(int key) { return find(root, key) != nullptr; }

    int height() { return height(root); }

    void inorder()
    {
        inorder(root);
        cout << endl;
    }

    void preorder()
    {
        preorder(root);
        cout << endl;
    }
};
