// Plain, unbalanced BST - left subtree always smaller, right always
// bigger, so inorder traversal comes out sorted for free. All the
// operations below are O(h) where h is the tree's height, which is
// O(log n) on average but degrades to O(n) if you insert already-sorted
// data (the tree turns into a straight line). AVLTree.cpp fixes that
// by rebalancing after every change.
#include <iostream>
using namespace std;

class Node
{
public:
    int data;
    Node *left;
    Node *right;

    Node(int val) : data(val), left(nullptr), right(nullptr) {}
};

class BinarySearchTree
{
private:
    Node *root;

    Node *insert(Node *node, int data)
    {
        if (node == nullptr)
            return new Node(data);

        if (data < node->data)
            node->left = insert(node->left, data);
        else if (data > node->data)
            node->right = insert(node->right, data);
        // equal values are silently ignored - no duplicates

        return node;
    }

    Node *findMin(Node *node)
    {
        while (node != nullptr && node->left != nullptr)
            node = node->left;
        return node;
    }

    Node *findMax(Node *node)
    {
        while (node != nullptr && node->right != nullptr)
            node = node->right;
        return node;
    }

    Node *remove(Node *node, int data)
    {
        if (node == nullptr)
            return nullptr;

        if (data < node->data)
            node->left = remove(node->left, data);
        else if (data > node->data)
            node->right = remove(node->right, data);
        else
        {
            // 0 or 1 child - just promote whichever child is there (or
            // nullptr if it's a leaf)
            if (node->left == nullptr)
            {
                Node *temp = node->right;
                delete node;
                return temp;
            }
            if (node->right == nullptr)
            {
                Node *temp = node->left;
                delete node;
                return temp;
            }

            // 2 children: pull up the inorder successor's value (the
            // smallest one bigger than this node) and remove it from
            // where it actually lives - that spot is always a 0/1-child case
            Node *successor = findMin(node->right);
            node->data = successor->data;
            node->right = remove(node->right, successor->data);
        }
        return node;
    }

    Node *find(Node *node, int data)
    {
        if (node == nullptr || node->data == data)
            return node;

        if (data < node->data)
            return find(node->left, data);
        return find(node->right, data);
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

    void postorder(Node *node)
    {
        if (node == nullptr)
            return;
        postorder(node->left);
        postorder(node->right);
        cout << node->data << " ";
    }

    int height(Node *node)
    {
        if (node == nullptr)
            return 0;
        return 1 + max(height(node->left), height(node->right));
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
    BinarySearchTree() : root(nullptr) {}

    // it owns its nodes, so a copy would free them a second time
    BinarySearchTree(const BinarySearchTree &) = delete;
    BinarySearchTree &operator=(const BinarySearchTree &) = delete;
    ~BinarySearchTree() { destroy(root); }

    void insert(int data) { root = insert(root, data); }

    void remove(int data) { root = remove(root, data); }

    bool search(int data) { return find(root, data) != nullptr; }

    int findMin()
    {
        Node *node = findMin(root);
        if (node == nullptr)
        {
            cout << "Empty Tree\n";
            return -1;
        }
        return node->data;
    }

    int findMax()
    {
        Node *node = findMax(root);
        if (node == nullptr)
        {
            cout << "Empty Tree\n";
            return -1;
        }
        return node->data;
    }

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

    void postorder()
    {
        postorder(root);
        cout << endl;
    }

    int height() { return height(root); }

    bool isEmpty() { return root == nullptr; }
};
