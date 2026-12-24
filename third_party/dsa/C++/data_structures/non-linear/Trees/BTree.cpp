// B-Tree of minimum degree T=3 - every node (except root) holds between
// T-1 and 2T-1 keys, keeping the tree wide and shallow (this is the
// classic on-disk-friendly structure: fewer levels means fewer disk
// reads). Insertion always goes into a leaf; instead of splitting on the
// way back up like the B+Tree does, this proactively splits any full
// child it passes through on the way down, which guarantees the node
// being recursed into always has room.
#include <iostream>
using namespace std;

const int T = 3;

class BTreeNode
{
public:
    int keys[2 * T - 1];
    BTreeNode *children[2 * T];
    int numKeys;
    bool isLeaf;

    BTreeNode(bool leaf) : numKeys(0), isLeaf(leaf)
    {
        for (int i = 0; i < 2 * T; i++)
            children[i] = nullptr;
    }
};

class BTree
{
private:
    BTreeNode *root;

    // child is full (2T-1 keys) - carve off its right half into a new
    // sibling, and push the middle key up into parent to separate them
    void splitChild(BTreeNode *parent, int index, BTreeNode *child)
    {
        BTreeNode *sibling = new BTreeNode(child->isLeaf);
        sibling->numKeys = T - 1;

        for (int i = 0; i < T - 1; i++)
            sibling->keys[i] = child->keys[i + T];

        if (!child->isLeaf)
            for (int i = 0; i < T; i++)
                sibling->children[i] = child->children[i + T];

        child->numKeys = T - 1;

        // make room in parent for the new sibling pointer and key
        for (int i = parent->numKeys; i >= index + 1; i--)
            parent->children[i + 1] = parent->children[i];
        parent->children[index + 1] = sibling;

        for (int i = parent->numKeys - 1; i >= index; i--)
            parent->keys[i + 1] = parent->keys[i];
        parent->keys[index] = child->keys[T - 1];

        parent->numKeys++;
    }

    // assumes node isn't full - inserts here if it's a leaf, otherwise
    // finds the right child and, if THAT child happens to be full,
    // splits it first so the recursive call always lands on room
    void insertNonFull(BTreeNode *node, int key)
    {
        int i = node->numKeys - 1;

        if (node->isLeaf)
        {
            while (i >= 0 && node->keys[i] > key)
            {
                node->keys[i + 1] = node->keys[i];
                i--;
            }
            node->keys[i + 1] = key;
            node->numKeys++;
        }
        else
        {
            while (i >= 0 && node->keys[i] > key)
                i--;
            i++;

            if (node->children[i]->numKeys == 2 * T - 1)
            {
                splitChild(node, i, node->children[i]);
                // the split may have pushed a key up that changes which
                // side the key we're inserting actually belongs on
                if (node->keys[i] < key)
                    i++;
            }
            insertNonFull(node->children[i], key);
        }
    }

    BTreeNode *search(BTreeNode *node, int key)
    {
        if (node == nullptr)
            return nullptr;

        int i = 0;
        while (i < node->numKeys && key > node->keys[i])
            i++;

        if (i < node->numKeys && node->keys[i] == key)
            return node;

        if (node->isLeaf)
            return nullptr;

        return search(node->children[i], key);
    }

    void traverse(BTreeNode *node)
    {
        if (node == nullptr)
            return;
        int i;
        for (i = 0; i < node->numKeys; i++)
        {
            if (!node->isLeaf)
                traverse(node->children[i]);
            cout << node->keys[i] << " ";
        }
        if (!node->isLeaf)
            traverse(node->children[i]);
    }

    // first key index that's >= key - either the key itself if present,
    // or the child slot that would contain it
    int findKey(BTreeNode *node, int key)
    {
        int index = 0;
        while (index < node->numKeys && node->keys[index] < key)
            index++;
        return index;
    }

    // largest key in the subtree just left of keys[index] - i.e. the
    // rightmost leaf you reach by always taking the last child
    int getPredecessor(BTreeNode *node, int index)
    {
        BTreeNode *curr = node->children[index];
        while (!curr->isLeaf)
            curr = curr->children[curr->numKeys];
        return curr->keys[curr->numKeys - 1];
    }

    // mirror of getPredecessor: smallest key in the subtree just right
    // of keys[index]
    int getSuccessor(BTreeNode *node, int index)
    {
        BTreeNode *curr = node->children[index + 1];
        while (!curr->isLeaf)
            curr = curr->children[0];
        return curr->keys[0];
    }

    // glues child, the key between them, and sibling into one node -
    // used when neither neighbor can spare a key to borrow, since
    // merging is the only way to fix an underflow at that point
    void merge(BTreeNode *node, int index)
    {
        BTreeNode *child = node->children[index];
        BTreeNode *sibling = node->children[index + 1];

        child->keys[T - 1] = node->keys[index];
        for (int i = 0; i < sibling->numKeys; i++)
            child->keys[i + T] = sibling->keys[i];

        if (!child->isLeaf)
            for (int i = 0; i <= sibling->numKeys; i++)
                child->children[i + T] = sibling->children[i];

        for (int i = index + 1; i < node->numKeys; i++)
            node->keys[i - 1] = node->keys[i];
        for (int i = index + 2; i <= node->numKeys; i++)
            node->children[i - 1] = node->children[i];

        child->numKeys += sibling->numKeys + 1;
        node->numKeys--;
        delete sibling;
    }

    // steals the last key from the left sibling (rotating it through the
    // parent) to keep child above the minimum key count without a full merge
    void borrowFromPrev(BTreeNode *node, int index)
    {
        BTreeNode *child = node->children[index];
        BTreeNode *sibling = node->children[index - 1];

        for (int i = child->numKeys - 1; i >= 0; i--)
            child->keys[i + 1] = child->keys[i];
        if (!child->isLeaf)
            for (int i = child->numKeys; i >= 0; i--)
                child->children[i + 1] = child->children[i];

        child->keys[0] = node->keys[index - 1];
        if (!child->isLeaf)
            child->children[0] = sibling->children[sibling->numKeys];

        node->keys[index - 1] = sibling->keys[sibling->numKeys - 1];

        child->numKeys++;
        sibling->numKeys--;
    }

    // mirror of borrowFromPrev - steals the first key from the right sibling
    void borrowFromNext(BTreeNode *node, int index)
    {
        BTreeNode *child = node->children[index];
        BTreeNode *sibling = node->children[index + 1];

        child->keys[child->numKeys] = node->keys[index];
        if (!child->isLeaf)
            child->children[child->numKeys + 1] = sibling->children[0];

        node->keys[index] = sibling->keys[0];

        for (int i = 1; i < sibling->numKeys; i++)
            sibling->keys[i - 1] = sibling->keys[i];
        if (!sibling->isLeaf)
            for (int i = 1; i <= sibling->numKeys; i++)
                sibling->children[i - 1] = sibling->children[i];

        child->numKeys++;
        sibling->numKeys--;
    }

    // called when children[index] has dropped below T-1 keys - prefers
    // borrowing from a sibling that has spare keys (cheaper, no merge),
    // and only merges as a last resort when both neighbors are also at
    // the minimum
    void fill(BTreeNode *node, int index)
    {
        if (index != 0 && node->children[index - 1]->numKeys >= T)
            borrowFromPrev(node, index);
        else if (index != node->numKeys && node->children[index + 1]->numKeys >= T)
            borrowFromNext(node, index);
        else if (index != node->numKeys)
            merge(node, index);
        else
            merge(node, index - 1); // no right sibling, merge with the left one instead
    }

    void removeFromLeaf(BTreeNode *node, int index)
    {
        for (int i = index + 1; i < node->numKeys; i++)
            node->keys[i - 1] = node->keys[i];
        node->numKeys--;
    }

    // key to remove is in an internal node - can't just delete it
    // outright without leaving a hole, so swap in a predecessor or
    // successor (whichever side has enough keys to spare) and recurse
    // down to remove that value instead, or merge if neither side can spare one
    void removeFromNonLeaf(BTreeNode *node, int index)
    {
        int key = node->keys[index];

        if (node->children[index]->numKeys >= T)
        {
            int pred = getPredecessor(node, index);
            node->keys[index] = pred;
            removeKey(node->children[index], pred);
        }
        else if (node->children[index + 1]->numKeys >= T)
        {
            int succ = getSuccessor(node, index);
            node->keys[index] = succ;
            removeKey(node->children[index + 1], succ);
        }
        else
        {
            merge(node, index);
            removeKey(node->children[index], key);
        }
    }

    void removeKey(BTreeNode *node, int key)
    {
        int index = findKey(node, key);

        if (index < node->numKeys && node->keys[index] == key)
        {
            if (node->isLeaf)
                removeFromLeaf(node, index);
            else
                removeFromNonLeaf(node, index);
        }
        else
        {
            if (node->isLeaf)
            {
                cout << "Key " << key << " not found\n";
                return;
            }

            bool isLastChild = (index == node->numKeys);

            // top up the child before descending into it, so we never
            // recurse into a node that's already at the minimum and
            // about to underflow
            if (node->children[index]->numKeys < T)
                fill(node, index);

            if (isLastChild && index > node->numKeys)
                removeKey(node->children[index - 1], key);
            else
                removeKey(node->children[index], key);
        }
    }

    void destroy(BTreeNode *node)
    {
        if (node == nullptr)
            return;
        if (!node->isLeaf)
            for (int i = 0; i <= node->numKeys; i++)
                destroy(node->children[i]);
        delete node;
    }

public:
    BTree() : root(nullptr) {}

    // it owns its nodes, so a copy would free them a second time
    BTree(const BTree &) = delete;
    BTree &operator=(const BTree &) = delete;
    ~BTree() { destroy(root); }

    void insert(int key)
    {
        if (root == nullptr)
        {
            root = new BTreeNode(true);
            root->keys[0] = key;
            root->numKeys = 1;
            return;
        }

        // root is full - this is the one case splitChild can't handle on
        // its own (no parent to push a key into), so grow the tree by
        // making a fresh root and splitting the old root under it
        if (root->numKeys == 2 * T - 1)
        {
            BTreeNode *newRoot = new BTreeNode(false);
            newRoot->children[0] = root;
            splitChild(newRoot, 0, root);

            int i = (newRoot->keys[0] < key) ? 1 : 0;
            insertNonFull(newRoot->children[i], key);
            root = newRoot;
        }
        else
        {
            insertNonFull(root, key);
        }
    }

    void remove(int key)
    {
        if (root == nullptr)
        {
            cout << "Tree is empty\n";
            return;
        }

        removeKey(root, key);

        // root emptied out (its one remaining key got merged away) -
        // shrink the tree by making its only child the new root
        if (root->numKeys == 0)
        {
            BTreeNode *oldRoot = root;
            root = root->isLeaf ? nullptr : root->children[0];
            delete oldRoot;
        }
    }

    bool search(int key) { return search(root, key) != nullptr; }

    void traverse()
    {
        traverse(root);
        cout << endl;
    }
};
