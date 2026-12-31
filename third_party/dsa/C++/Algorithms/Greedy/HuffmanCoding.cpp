// Huffman Coding - builds an optimal prefix-free binary code for a set
// of symbols based on frequency. Greedy step: repeatedly merge the two
// least frequent nodes into a new parent node. Doing this bottom-up
// guarantees rarer symbols end up deeper in the tree (longer codes)
// and common ones stay shallow (shorter codes), which minimizes the
// total encoded length. O(n log n) thanks to the heap.
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

struct Node {
    char ch;
    int freq;
    Node *left, *right;

    Node(char c, int f, Node *l, Node *r) : ch(c), freq(f), left(l), right(r) {}
};

// min-heap by frequency - std::priority_queue is max-heap by default,
// so this comparator flips it to pull out the smallest freq first
struct CompareNodes {
    bool operator()(Node *a, Node *b) { return a->freq > b->freq; }
};

// walks root to leaf, recording the path as a bit string (0 = left, 1 = right) -
// that bit string is the symbol's Huffman code
void printCodes(Node *root, vector<int> &code) {
    if (!root->left && !root->right) {
        cout << root->ch << ": ";
        if (code.empty())
            cout << 0;  // a tree with one letter still gives it one bit
        for (int bit : code)
            cout << bit;
        cout << endl;
        return;
    }

    code.push_back(0);
    printCodes(root->left, code);
    code.pop_back();

    code.push_back(1);
    printCodes(root->right, code);
    code.pop_back();
}

// frees the tree bottom-up: children before their parent
void freeTree(Node *root) {
    if (!root)
        return;
    freeTree(root->left);
    freeTree(root->right);
    delete root;
}

void huffmanCoding(vector<char> &chars, vector<int> &freq) {
    if (chars.empty())
        return;

    priority_queue<Node *, vector<Node *>, CompareNodes> heap;

    // start with one leaf per symbol
    for (size_t i = 0; i < chars.size(); i++)
        heap.push(new Node(chars[i], freq[i], nullptr, nullptr));

    // repeatedly combine the two rarest nodes until only the root is left -
    // the '$' character just marks an internal node, it's never actually encoded
    while (heap.size() > 1) {
        Node *left = heap.top();
        heap.pop();
        Node *right = heap.top();
        heap.pop();
        heap.push(new Node('$', left->freq + right->freq, left, right));
    }

    Node *root = heap.top();
    vector<int> code;
    printCodes(root, code);
    freeTree(root);
}

int main() {
    vector<char> chars = {'a', 'b', 'c', 'd', 'e', 'f'};
    vector<int> freq = {5, 9, 12, 13, 16, 45};

    huffmanCoding(chars, freq);
    return 0;
}
