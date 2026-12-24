// Priority queue built on top of a plain BST rather than a heap. Max is
// always the rightmost node, so peek/extract are O(h) where h is the
// tree height - O(log n) if you get lucky with insertion order, but
// same O(n) worst case as any unbalanced BST if data comes in sorted.
// A heap (see HeapPriorityQueue) guarantees O(log n) regardless.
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

class PriorityQueue
{
private:
    Node *root;

    // standard BST insert - no balancing, so shape depends entirely on
    // the order values come in
    Node *insert(Node *node, int data)
    {
        if (node == nullptr)
            return new Node(data);

        if (data < node->data)
            node->left = insert(node->left, data);
        else
            node->right = insert(node->right, data);

        return node;
    }

    // max lives as far right as you can go
    Node *findMax(Node *node)
    {
        while (node != nullptr && node->right != nullptr)
            node = node->right;
        return node;
    }

    // walks to the rightmost node and snips it off, promoting its left
    // child (if any) into its spot - the rightmost node can only ever
    // have a left child, never a right one, so this is the whole story
    Node *deleteMax(Node *node)
    {
        if (node->right == nullptr)
        {
            Node *left = node->left;
            delete node;
            return left;
        }
        node->right = deleteMax(node->right);
        return node;
    }

    void inorder(Node *node)
    {
        if (node == nullptr)
            return;
        inorder(node->left);
        cout << node->data << " ";
        inorder(node->right);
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
    PriorityQueue() : root(nullptr) {}

    // it owns its nodes, so a copy would free them a second time
    PriorityQueue(const PriorityQueue &) = delete;
    PriorityQueue &operator=(const PriorityQueue &) = delete;
    ~PriorityQueue() { destroy(root); }

    bool isEmpty() { return root == nullptr; }

    void insert(int data) { root = insert(root, data); }

    int peekMax()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return -1;
        }
        return findMax(root)->data;
    }

    int extractMax()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return -1;
        }
        int maxValue = findMax(root)->data;
        root = deleteMax(root);
        return maxValue;
    }

    void display()
    {
        if (isEmpty())
        {
            cout << "Queue is empty\n";
            return;
        }
        inorder(root);
        cout << endl;
    }
};
