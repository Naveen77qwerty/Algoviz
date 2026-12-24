// Another self-balancing BST, but instead of tracking exact heights
// like AVL does, it colors nodes red/black and enforces rules (root is
// black, red nodes never have red children, every root-to-leaf path has
// the same number of black nodes) that together guarantee height never
// exceeds ~2*log(n). Looser balance than AVL, which means more rotations
// saved on insert/delete at the cost of slightly deeper trees / slower lookups.
//
// Uses a sentinel `nil` node instead of nullptr for every leaf/missing
// child - that way every real node always has a valid, colorable parent
// and child to check without a ton of null-guarding everywhere.
#include <iostream>
using namespace std;

enum Color
{
    RED,
    BLACK
};

class Node
{
public:
    int data;
    Color color;
    Node *left, *right, *parent;

    Node(int val) : data(val), color(RED), left(nullptr), right(nullptr), parent(nullptr) {}
};

class RedBlackTree
{
private:
    Node *root;
    Node *nil;

    // x moves down to become y's left child, y takes x's old spot in
    // the tree - standard BST rotation, same shape as AVL's rotateLeft
    void leftRotate(Node *x)
    {
        Node *y = x->right;
        x->right = y->left;
        if (y->left != nil)
            y->left->parent = x;

        y->parent = x->parent;
        if (x->parent == nil)
            root = y;
        else if (x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;

        y->left = x;
        x->parent = y;
    }

    // mirror of leftRotate
    void rightRotate(Node *x)
    {
        Node *y = x->left;
        x->left = y->right;
        if (y->right != nil)
            y->right->parent = x;

        y->parent = x->parent;
        if (x->parent == nil)
            root = y;
        else if (x == x->parent->right)
            x->parent->right = y;
        else
            x->parent->left = y;

        y->right = x;
        x->parent = y;
    }

    // new nodes always start RED (adding a black node would break the
    // black-height rule on just that one path), so the only possible
    // violation is a red node with a red parent - this walks up fixing
    // exactly that, case by case, until the violation resolves or we hit the root
    void insertFixup(Node *z)
    {
        while (z->parent->color == RED)
        {
            if (z->parent == z->parent->parent->left)
            {
                Node *uncle = z->parent->parent->right;
                if (uncle->color == RED)
                {
                    // uncle is also red: just recolor and push the
                    // "problem" up to the grandparent instead of rotating
                    z->parent->color = BLACK;
                    uncle->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                }
                else
                {
                    // uncle is black: this needs an actual rotation to
                    // fix locally. If z is a "zig-zag" child, one rotate
                    // first straightens it into a line
                    if (z == z->parent->right)
                    {
                        z = z->parent;
                        leftRotate(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rightRotate(z->parent->parent);
                }
            }
            else
            {
                Node *uncle = z->parent->parent->left;
                if (uncle->color == RED)
                {
                    z->parent->color = BLACK;
                    uncle->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                }
                else
                {
                    if (z == z->parent->left)
                    {
                        z = z->parent;
                        rightRotate(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    leftRotate(z->parent->parent);
                }
            }
        }
        root->color = BLACK; // root is always black, no matter what the loop did
    }

    // swaps the subtree rooted at u for the one rooted at v by rewiring
    // u's parent to point at v - doesn't touch v's own children, callers
    // handle that part themselves
    void transplant(Node *u, Node *v)
    {
        if (u->parent == nil)
            root = v;
        else if (u == u->parent->left)
            u->parent->left = v;
        else
            u->parent->right = v;
        v->parent = u->parent;
    }

    Node *minimum(Node *node)
    {
        while (node->left != nil)
            node = node->left;
        return node;
    }

    // x carries a "double black" - deleting a black node without this
    // fixup would shorten one root-to-leaf path's black count relative
    // to the others, so x is treated as having an extra unit of
    // black-ness that needs to be pushed up or resolved via rotation
    void deleteFixup(Node *x)
    {
        while (x != root && x->color == BLACK)
        {
            if (x == x->parent->left)
            {
                Node *sibling = x->parent->right;
                if (sibling->color == RED)
                {
                    // red sibling: rotate it out of the way so we get a
                    // black sibling to work with in the cases below
                    sibling->color = BLACK;
                    x->parent->color = RED;
                    leftRotate(x->parent);
                    sibling = x->parent->right;
                }
                if (sibling->left->color == BLACK && sibling->right->color == BLACK)
                {
                    // sibling has no red children to borrow from - push
                    // the double-black up to the parent instead
                    sibling->color = RED;
                    x = x->parent;
                }
                else
                {
                    if (sibling->right->color == BLACK)
                    {
                        // sibling's red child is on the wrong side -
                        // rotate within the sibling to move it into position
                        sibling->left->color = BLACK;
                        sibling->color = RED;
                        rightRotate(sibling);
                        sibling = x->parent->right;
                    }
                    // now sibling's far child is red - one rotation at
                    // the parent resolves the double-black for good
                    sibling->color = x->parent->color;
                    x->parent->color = BLACK;
                    sibling->right->color = BLACK;
                    leftRotate(x->parent);
                    x = root;
                }
            }
            else
            {
                Node *sibling = x->parent->left;
                if (sibling->color == RED)
                {
                    sibling->color = BLACK;
                    x->parent->color = RED;
                    rightRotate(x->parent);
                    sibling = x->parent->left;
                }
                if (sibling->right->color == BLACK && sibling->left->color == BLACK)
                {
                    sibling->color = RED;
                    x = x->parent;
                }
                else
                {
                    if (sibling->left->color == BLACK)
                    {
                        sibling->right->color = BLACK;
                        sibling->color = RED;
                        leftRotate(sibling);
                        sibling = x->parent->left;
                    }
                    sibling->color = x->parent->color;
                    x->parent->color = BLACK;
                    sibling->left->color = BLACK;
                    rightRotate(x->parent);
                    x = root;
                }
            }
        }
        x->color = BLACK; // absorb the remaining double-black by just coloring x black
    }

    Node *findNode(int key)
    {
        Node *node = root;
        while (node != nil && node->data != key)
            node = (key < node->data) ? node->left : node->right;
        return node == nil ? nullptr : node;
    }

    void inorder(Node *node)
    {
        if (node == nil)
            return;
        inorder(node->left);
        cout << node->data << "(" << (node->color == RED ? "R" : "B") << ") ";
        inorder(node->right);
    }

    void destroy(Node *node)
    {
        if (node == nil)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    // the sentinel points to itself all around so any traversal that
    // wanders into "empty space" just stays on nil instead of crashing
    RedBlackTree()
    {
        nil = new Node(0);
        nil->color = BLACK;
        nil->left = nil->right = nil->parent = nil;
        root = nil;
    }

    // it owns its nodes, so a copy would free them a second time
    RedBlackTree(const RedBlackTree &) = delete;
    RedBlackTree &operator=(const RedBlackTree &) = delete;
    ~RedBlackTree()
    {
        destroy(root);
        delete nil;
    }

    void insert(int data)
    {
        Node *z = new Node(data);
        z->left = z->right = z->parent = nil;

        Node *y = nil;
        Node *x = root;

        while (x != nil)
        {
            y = x;
            if (z->data < x->data)
                x = x->left;
            else if (z->data > x->data)
                x = x->right;
            else
            {
                delete z;
                return;
            }
        }

        z->parent = y;
        if (y == nil)
            root = z;
        else if (z->data < y->data)
            y->left = z;
        else
            y->right = z;

        insertFixup(z); // z started red, so this cleans up any red-red violation it caused
    }

    void remove(int key)
    {
        Node *z = findNode(key);
        if (z == nullptr)
        {
            cout << "Key " << key << " not found\n";
            return;
        }

        Node *y = z;
        Node *x;
        Color yOriginalColor = y->color; // color that's actually leaving the tree

        if (z->left == nil)
        {
            x = z->right;
            transplant(z, z->right);
        }
        else if (z->right == nil)
        {
            x = z->left;
            transplant(z, z->left);
        }
        else
        {
            // two children: same trick as a plain BST delete - splice in
            // the inorder successor, but here we also need to track
            // which color got removed so we know whether fixup is needed
            y = minimum(z->right);
            yOriginalColor = y->color;
            x = y->right;

            if (y->parent == z)
            {
                x->parent = y;
            }
            else
            {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }

            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }

        delete z;
        // only removing a black node can break the black-height
        // invariant - losing a red node never affects any path's count
        if (yOriginalColor == BLACK)
            deleteFixup(x);
    }

    bool search(int key) { return findNode(key) != nullptr; }

    void inorder()
    {
        inorder(root);
        cout << endl;
    }
};
