// B+ tree of order ORDER (max ORDER-1 keys per node, max ORDER children).
// Unlike a plain BST/B-tree, only leaf nodes hold the actual data - internal
// nodes just exist to route searches to the right leaf, and leaves are
// chained together via "next" so a range scan can walk them like a linked
// list instead of re-descending the tree for every value. That's what
// makes rangeQuery cheap. Every leaf sits at the same depth, so search,
// insert and delete are all O(log n).
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define ORDER 4

struct BPlusTreeNode {
  // one slot more than a node keeps: an insert fills a node to ORDER keys
  // (and ORDER + 1 children) before insertRec splits it
  int keys[ORDER];
  struct BPlusTreeNode *children[ORDER + 1];  // unused in leaves; index i is the subtree with keys < keys[i]
  struct BPlusTreeNode *next;             // chains leaves together for range scans, NULL in internal nodes
  int numKeys;
  bool isLeaf;
};

struct BPlusTreeNode *createNode(bool isLeaf) {
  struct BPlusTreeNode *node =
      (struct BPlusTreeNode *)malloc(sizeof(struct BPlusTreeNode));
  node->isLeaf = isLeaf;
  node->numKeys = 0;
  node->next = NULL;
  for (int i = 0; i <= ORDER; i++)
    node->children[i] = NULL;
  return node;
}

// descends from root to the leaf that would hold key - at each internal
// node, find the first key bigger than the one we're after, that tells
// us which child subtree to follow
struct BPlusTreeNode *findLeaf(struct BPlusTreeNode *root, int key) {
  struct BPlusTreeNode *curr = root;
  while (!curr->isLeaf) {
    int i = 0;
    while (i < curr->numKeys && key >= curr->keys[i])
      i++;
    curr = curr->children[i];
  }
  return curr;
}

bool search(struct BPlusTreeNode *root, int key) {
  if (root == NULL)
    return false;

  struct BPlusTreeNode *leaf = findLeaf(root, key);
  for (int i = 0; i < leaf->numKeys; i++)
    if (leaf->keys[i] == key)
      return true;
  return false;
}

// shifts keys/children right to make room, then drops in a new
// separator key and its right-hand child - used after a child node
// splits and needs to be registered in its parent
void insertIntoNode(struct BPlusTreeNode *node, int index, int key,
                     struct BPlusTreeNode *right) {
  for (int i = node->numKeys; i > index; i--)
    node->keys[i] = node->keys[i - 1];
  for (int i = node->numKeys + 1; i > index + 1; i--)
    node->children[i] = node->children[i - 1];

  node->keys[index] = key;
  node->children[index + 1] = right;
  node->numKeys++;
}

// internal node overflowed - the middle key gets pushed up to the
// parent (it doesn't survive in either half, unlike a leaf split)
// while everything after it moves into a brand new right sibling
struct BPlusTreeNode *splitInternal(struct BPlusTreeNode *node, int *upKey) {
  int mid = node->numKeys / 2;
  *upKey = node->keys[mid];

  struct BPlusTreeNode *right = createNode(false);
  right->numKeys = node->numKeys - mid - 1;

  for (int i = 0; i < right->numKeys; i++)
    right->keys[i] = node->keys[mid + 1 + i];
  for (int i = 0; i <= right->numKeys; i++)
    right->children[i] = node->children[mid + 1 + i];

  node->numKeys = mid;
  return right;
}

// leaf overflowed - unlike splitInternal, the middle key is copied up
// (not removed) since leaves need to keep every actual data key. The
// new right leaf is spliced into the "next" chain right after this one
// so range scans still see every key in order.
struct BPlusTreeNode *splitLeaf(struct BPlusTreeNode *leaf) {
  int mid = (ORDER - 1 + 1) / 2;

  struct BPlusTreeNode *right = createNode(true);
  right->numKeys = leaf->numKeys - mid;

  for (int i = 0; i < right->numKeys; i++)
    right->keys[i] = leaf->keys[mid + i];

  leaf->numKeys = mid;
  right->next = leaf->next;
  leaf->next = right;
  return right;
}

// recurses down to the right leaf, inserts, and splits on the way back
// up if a node overflowed - returns true when a split happened so the
// caller knows it needs to register the promoted key/child itself
bool insertRec(struct BPlusTreeNode *node, int key, int *promotedKey,
               struct BPlusTreeNode **promotedRight) {
  if (node->isLeaf) {
    int i = node->numKeys - 1;
    while (i >= 0 && node->keys[i] > key) {
      node->keys[i + 1] = node->keys[i];
      i--;
    }
    node->keys[i + 1] = key;
    node->numKeys++;

    if (node->numKeys < ORDER)
      return false;

    struct BPlusTreeNode *right = splitLeaf(node);
    *promotedKey = right->keys[0];
    *promotedRight = right;
    return true;
  }

  int i = 0;
  while (i < node->numKeys && key >= node->keys[i])
    i++;

  int childKey;
  struct BPlusTreeNode *childRight;
  bool childSplit = insertRec(node->children[i], key, &childKey, &childRight);

  if (!childSplit)
    return false;

  insertIntoNode(node, i, childKey, childRight);

  if (node->numKeys < ORDER)
    return false;

  struct BPlusTreeNode *right = splitInternal(node, promotedKey);
  *promotedRight = right;
  return true;
}

struct BPlusTreeNode *insert(struct BPlusTreeNode *root, int key) {
  if (root == NULL) {
    root = createNode(true);
    root->keys[0] = key;
    root->numKeys = 1;
    return root;
  }

  int promotedKey;
  struct BPlusTreeNode *promotedRight;
  bool split = insertRec(root, key, &promotedKey, &promotedRight);

  // if the split bubbled all the way up to the root, the tree grows a
  // new level - this is the only place tree height ever increases
  if (split) {
    struct BPlusTreeNode *newRoot = createNode(false);
    newRoot->keys[0] = promotedKey;
    newRoot->children[0] = root;
    newRoot->children[1] = promotedRight;
    newRoot->numKeys = 1;
    root = newRoot;
  }

  return root;
}

// drop down the leftmost path to reach the very first leaf, then just
// follow "next" pointers to print every key in sorted order without
// ever touching an internal node again
void traverseLeaves(struct BPlusTreeNode *root) {
  if (root == NULL)
    return;

  struct BPlusTreeNode *leaf = root;
  while (!leaf->isLeaf)
    leaf = leaf->children[0];

  while (leaf != NULL) {
    for (int i = 0; i < leaf->numKeys; i++)
      printf("%d ", leaf->keys[i]);
    leaf = leaf->next;
  }
  printf("\n");
}

// this is the whole reason B+ trees chain their leaves: find where low
// would live with one O(log n) descent, then just walk sideways
// through the linked leaves collecting anything up to high - no need
// to search from the root again for each value in range
void rangeQuery(struct BPlusTreeNode *root, int low, int high) {
  if (root == NULL)
    return;

  struct BPlusTreeNode *leaf = findLeaf(root, low);
  while (leaf != NULL) {
    for (int i = 0; i < leaf->numKeys; i++)
      if (leaf->keys[i] >= low && leaf->keys[i] <= high)
        printf("%d ", leaf->keys[i]);
    leaf = leaf->next;
  }
  printf("\n");
}

// frees the tree: an internal node's children first, then the node
void freeTree(struct BPlusTreeNode *node) {
  if (node == NULL)
    return;
  if (!node->isLeaf)
    for (int i = 0; i <= node->numKeys; i++)
      freeTree(node->children[i]);
  free(node);
}
