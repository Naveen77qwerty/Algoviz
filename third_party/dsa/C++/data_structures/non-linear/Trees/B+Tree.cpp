// B+ Tree of order 4 - like a B-Tree, but all the actual data lives in
// the leaves, and internal nodes just hold routing keys to guide the
// search. The leaves are additionally chained together via `next`,
// which is the whole point: it makes range queries and full scans a
// simple linked-list walk instead of an inorder traversal. Insert keeps
// nodes between half-full and full by splitting a node in two the
// moment it overflows past ORDER keys, and pushing the split point up
// to the parent - height stays O(log n) since every leaf is the same depth.
#include <iostream>
using namespace std;

const int ORDER = 4;

class BPlusTreeNode
{
public:
    // one slot more than a node keeps: an insert fills a node to ORDER keys
    // (and ORDER + 1 children) before it is split
    int keys[ORDER];
    BPlusTreeNode *children[ORDER + 1]; // unused on leaf nodes
    BPlusTreeNode *next;            // leaf-to-leaf chain, nullptr on internal nodes
    int numKeys;
    bool isLeaf;

    BPlusTreeNode(bool leaf) : next(nullptr), numKeys(0), isLeaf(leaf)
    {
        for (int i = 0; i <= ORDER; i++)
            children[i] = nullptr;
    }
};

class BPlusTree
{
private:
    BPlusTreeNode *root;

    // walks down picking the child whose key range covers `key`, until
    // it lands on the leaf that would hold it
    BPlusTreeNode *findLeaf(int key)
    {
        BPlusTreeNode *curr = root;
        while (!curr->isLeaf)
        {
            int i = 0;
            while (i < curr->numKeys && key >= curr->keys[i])
                i++;
            curr = curr->children[i];
        }
        return curr;
    }

    // shifts keys/children right to open a gap at `index`, then drops
    // in the key promoted from a child split plus its new right sibling
    void insertIntoNode(BPlusTreeNode *node, int index, int key, BPlusTreeNode *right)
    {
        for (int i = node->numKeys; i > index; i--)
            node->keys[i] = node->keys[i - 1];
        for (int i = node->numKeys + 1; i > index + 1; i--)
            node->children[i] = node->children[i - 1];

        node->keys[index] = key;
        node->children[index + 1] = right;
        node->numKeys++;
    }

    // splits an overflowing internal node in half; the middle key moves
    // up to the parent (via upKey) rather than staying in either half,
    // which is what's different from splitting a leaf
    BPlusTreeNode *splitInternal(BPlusTreeNode *node, int &upKey)
    {
        int mid = node->numKeys / 2;
        upKey = node->keys[mid];

        BPlusTreeNode *right = new BPlusTreeNode(false);
        right->numKeys = node->numKeys - mid - 1;

        for (int i = 0; i < right->numKeys; i++)
            right->keys[i] = node->keys[mid + 1 + i];
        for (int i = 0; i <= right->numKeys; i++)
            right->children[i] = node->children[mid + 1 + i];

        node->numKeys = mid;
        return right;
    }

    // splits an overflowing leaf; unlike splitInternal, the middle key
    // stays copied in the new right leaf too (it's real data, not just
    // a routing key), and the leaf chain gets relinked to keep the scan order
    BPlusTreeNode *splitLeaf(BPlusTreeNode *leaf)
    {
        int mid = ORDER / 2;

        BPlusTreeNode *right = new BPlusTreeNode(true);
        right->numKeys = leaf->numKeys - mid;

        for (int i = 0; i < right->numKeys; i++)
            right->keys[i] = leaf->keys[mid + i];

        leaf->numKeys = mid;
        right->next = leaf->next;
        leaf->next = right;
        return right;
    }

    // recurses down to the right leaf, inserts, and splits on the way
    // back up if a node overflowed - returns true (plus the promoted
    // key/sibling via the reference params) so the caller knows it needs
    // to absorb a new entry itself
    bool insertRec(BPlusTreeNode *node, int key, int &promotedKey, BPlusTreeNode *&promotedRight)
    {
        if (node->isLeaf)
        {
            // shift-and-insert to keep the leaf's keys sorted
            int i = node->numKeys - 1;
            while (i >= 0 && node->keys[i] > key)
            {
                node->keys[i + 1] = node->keys[i];
                i--;
            }
            node->keys[i + 1] = key;
            node->numKeys++;

            if (node->numKeys < ORDER)
                return false;

            BPlusTreeNode *right = splitLeaf(node);
            promotedKey = right->keys[0]; // leaf's first key doubles as the routing key
            promotedRight = right;
            return true;
        }

        int i = 0;
        while (i < node->numKeys && key >= node->keys[i])
            i++;

        int childKey;
        BPlusTreeNode *childRight;
        bool childSplit = insertRec(node->children[i], key, childKey, childRight);

        if (!childSplit)
            return false;

        insertIntoNode(node, i, childKey, childRight);

        if (node->numKeys < ORDER)
            return false;

        BPlusTreeNode *right = splitInternal(node, promotedKey);
        promotedRight = right;
        return true;
    }

    void destroy(BPlusTreeNode *node)
    {
        if (node == nullptr)
            return;
        if (!node->isLeaf)
            for (int i = 0; i <= node->numKeys; i++)
                destroy(node->children[i]);
        delete node;
    }

public:
    BPlusTree() : root(nullptr) {}

    // it owns its nodes, so a copy would free them a second time
    BPlusTree(const BPlusTree &) = delete;
    BPlusTree &operator=(const BPlusTree &) = delete;
    ~BPlusTree() { destroy(root); }

    void insert(int key)
    {
        if (root == nullptr)
        {
            root = new BPlusTreeNode(true);
            root->keys[0] = key;
            root->numKeys = 1;
            return;
        }

        int promotedKey;
        BPlusTreeNode *promotedRight;
        bool split = insertRec(root, key, promotedKey, promotedRight);

        // if the split bubbled all the way up to the root, grow the tree
        // by one level - this is the only place tree height increases
        if (split)
        {
            BPlusTreeNode *newRoot = new BPlusTreeNode(false);
            newRoot->keys[0] = promotedKey;
            newRoot->children[0] = root;
            newRoot->children[1] = promotedRight;
            newRoot->numKeys = 1;
            root = newRoot;
        }
    }

    bool search(int key)
    {
        if (root == nullptr)
            return false;

        BPlusTreeNode *leaf = findLeaf(key);
        for (int i = 0; i < leaf->numKeys; i++)
            if (leaf->keys[i] == key)
                return true;
        return false;
    }

    // this is the payoff of the leaf chain: find the leftmost leaf once,
    // then just follow `next` pointers to visit every key in sorted
    // order without ever touching the internal nodes again
    void traverseLeaves()
    {
        if (root == nullptr)
            return;

        BPlusTreeNode *leaf = root;
        while (!leaf->isLeaf)
            leaf = leaf->children[0];

        while (leaf != nullptr)
        {
            for (int i = 0; i < leaf->numKeys; i++)
                cout << leaf->keys[i] << " ";
            leaf = leaf->next;
        }
        cout << endl;
    }

    // jump straight to the leaf where `low` would live, then walk the
    // leaf chain forward, filtering until we pass `high` - no need to
    // scan keys smaller than `low` at all
    void rangeQuery(int low, int high)
    {
        if (root == nullptr)
            return;

        BPlusTreeNode *leaf = findLeaf(low);
        while (leaf != nullptr)
        {
            for (int i = 0; i < leaf->numKeys; i++)
                if (leaf->keys[i] >= low && leaf->keys[i] <= high)
                    cout << leaf->keys[i] << " ";
            leaf = leaf->next;
        }
        cout << endl;
    }
};
