// Rope.
// A binary tree that stores a long string as pieces. Leaves hold short
// chunks of text; each internal node stores the "weight" = total length of
// its LEFT subtree, which is enough to navigate by index.
// Why bother: with a plain array, inserting into / splitting / joining a
// huge string copies everything (O(n)). A rope concatenates by creating
// one new node (O(1)) and splits by cutting a path (O(log n) on a
// balanced rope). Text editors use this idea for large documents.
// This demo does not rebalance, so the log n bounds assume a balanced tree.
#include <iostream>
#include <string>
using namespace std;

/** Rope node: a leaf holds text; an internal node stores the length of its left subtree as its weight. */
struct Rope {
    Rope *left = nullptr, *right = nullptr;
    string text;     // used only on leaves
    int weight = 0;  // leaf: its length; internal: length of the left subtree
    /**
     * Tells whether this node is a leaf (holds text rather than children).
     *
     * @return true for a leaf
     */
    bool isLeaf() const { return !left && !right; }
};

/**
 * Creates a leaf node holding a copy of the text.
 *
 * @param s text to copy
 * @return the new leaf
 */
Rope *leaf(const string &s) {
    Rope *r = new Rope;
    r->text = s;
    r->weight = s.size();
    return r;
}

/**
 * Total length of the rope.
 *
 * @param r the rope
 * @return number of characters
 */
int length(const Rope *r) {
    if (!r)
        return 0;
    return r->isLeaf() ? r->weight : r->weight + length(r->right);
}

/**
 * Joins two ropes under a new root in O(1) (plus the length of a).
 *
 * @param a left rope
 * @param b right rope
 * @return the combined rope
 */
Rope *concat(Rope *a, Rope *b) {
    if (!a)
        return b;
    if (!b)
        return a;
    Rope *r = new Rope;
    r->left = a;
    r->right = b;
    r->weight = length(a);
    return r;
}

/**
 * Character at index i, found by walking down using the weights. O(depth).
 *
 * @param r the rope
 * @param i 0-based index
 * @return the character
 */
char charAt(const Rope *r, int i) {
    while (!r->isLeaf()) {
        if (i < r->weight) {
            r = r->left;
        } else {
            i -= r->weight;
            r = r->right;
        }
    }
    return r->text[i];
}

/**
 * Splits the rope into [0, i) and [i, end). Either result may be empty.
 * split into [0, i) and [i, end); either side may be nullptr
 *
 * @param r the rope (consumed)
 * @param i split position
 * @param outLeft receives the left part
 * @param outRight receives the right part
 */
void split(Rope *r, int i, Rope *&outLeft, Rope *&outRight) {
    if (!r) {
        outLeft = outRight = nullptr;
    } else if (r->isLeaf()) {
        if (i <= 0) {
            outLeft = nullptr;
            outRight = r;
        } else if (i >= r->weight) {
            outLeft = r;
            outRight = nullptr;
        } else {
            outLeft = leaf(r->text.substr(0, i));
            outRight = leaf(r->text.substr(i));
            delete r;
        }
    } else if (i < r->weight) {  // cut falls in the left subtree
        Rope *a, *b;
        split(r->left, i, a, b);
        outLeft = a;
        outRight = concat(b, r->right);
        delete r;
    } else {  // cut falls at or after the left subtree's end
        Rope *a, *b;
        split(r->right, i - r->weight, a, b);
        outLeft = concat(r->left, a);
        outRight = b;
        delete r;
    }
}

/**
 * Frees the rope.
 *
 * @param r the rope
 */
void freeRope(Rope *r) {
    if (!r)
        return;
    freeRope(r->left);
    freeRope(r->right);
    delete r;
}

/**
 * Inserts text at position i by split + concat.
 *
 * @param r the rope
 * @param i position to insert at
 * @param s text to insert
 * @return the new rope
 */
Rope *insert(Rope *r, int i, const string &s) {
    Rope *a, *b;
    split(r, i, a, b);
    return concat(concat(a, leaf(s)), b);
}

/**
 * Removes len characters starting at i by split + concat.
 * removes [i, i+len)
 *
 * @param r the rope
 * @param i first position to remove
 * @param len number of characters to remove
 * @return the new rope
 */
Rope *erase(Rope *r, int i, int len) {
    Rope *a, *b, *mid, *c;
    split(r, i, a, b);
    split(b, len, mid, c);
    freeRope(mid);  // discard the middle piece
    return concat(a, c);
}

/**
 * Prints the rope's text left to right.
 *
 * @param r the rope
 */
void print(const Rope *r) {
    if (!r)
        return;
    if (r->isLeaf()) {
        cout << r->text;
    } else {
        print(r->left);
        print(r->right);
    }
}

int main() {
    Rope *r = concat(leaf("Hello, "), leaf("world"));
    cout << "Rope: ";
    print(r);
    cout << "\nLength: " << length(r) << ", char at 7: " << charAt(r, 7) << "\n";

    r = insert(r, 5, " there");
    cout << "After insert: ";
    print(r);

    r = erase(r, 5, 6);
    cout << "\nAfter erase:  ";
    print(r);
    cout << "\n";

    freeRope(r);
    return 0;
}
