// Skip List.
// A sorted linked list with extra "express lane" pointers. Level 0 links
// every node; each higher level links a random ~half of the nodes below it.
// Search starts on the top lane, moves right while the next key is still
// smaller than the target, then drops down a level - like binary search on
// a list. Randomised levels give expected O(log n) search/insert/delete
// without any of the rebalancing a tree needs.
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <vector>
using namespace std;

const int MAX_LEVEL = 6;

/** Skip list node: a key plus one forward pointer per level it appears on. */
struct Node {
    int key;
    vector<Node *> next;  // next[i] = following node on level i
    Node(int key, int levels) : key(key), next(levels, nullptr) {}
};

/** Skip list of ints: sorted, no duplicates, expected O(log n) operations. */
class SkipList {
    Node *head;  // sentinel, holds no real key
    int level;   // highest level currently in use (0-based)

    /**
     * Picks a random tower height: each extra level has probability 1/2.
     * flip a coin until tails: P(level >= k) = 0.5^k
     *
     * @return level in [0, MAX_LEVEL - 1]
     */
    int randomLevel() {
        int lvl = 0;
        while (rand() % 2 == 0 && lvl < MAX_LEVEL - 1)
            lvl++;
        return lvl;
    }

public:
    SkipList() : head(new Node(0, MAX_LEVEL)), level(0) {}

    // it owns its nodes, so a copy would free them a second time
    SkipList(const SkipList &) = delete;
    SkipList &operator=(const SkipList &) = delete;
    ~SkipList() {
        Node *cur = head;
        while (cur) {
            Node *nxt = cur->next[0];
            delete cur;
            cur = nxt;
        }
    }

    /**
     * Looks for key. Expected O(log n).
     *
     * @param key key to find
     * @return true if the key is present
     */
    bool search(int key) const {
        Node *cur = head;
        for (int i = level; i >= 0; i--)
            while (cur->next[i] && cur->next[i]->key < key)
                cur = cur->next[i];
        cur = cur->next[0];
        return cur && cur->key == key;
    }

    /**
     * Inserts key (ignored if it already exists). Expected O(log n).
     *
     * @param key key to insert
     */
    void insert(int key) {
        // update[i] = last node before the insertion point on level i
        vector<Node *> update(MAX_LEVEL, head);
        Node *cur = head;
        for (int i = level; i >= 0; i--) {
            while (cur->next[i] && cur->next[i]->key < key)
                cur = cur->next[i];
            update[i] = cur;
        }

        cur = cur->next[0];
        if (cur && cur->key == key)
            return;  // no duplicates

        int lvl = randomLevel();
        if (lvl > level)
            level = lvl;  // update[] already defaults to head for new levels

        Node *node = new Node(key, MAX_LEVEL);
        for (int i = 0; i <= lvl; i++) {
            node->next[i] = update[i]->next[i];
            update[i]->next[i] = node;
        }
    }

    /**
     * Removes key. Expected O(log n).
     *
     * @param key key to remove
     * @return true if the key was found and removed
     */
    bool remove(int key) {
        vector<Node *> update(MAX_LEVEL, head);
        Node *cur = head;
        for (int i = level; i >= 0; i--) {
            while (cur->next[i] && cur->next[i]->key < key)
                cur = cur->next[i];
            update[i] = cur;
        }

        cur = cur->next[0];
        if (!cur || cur->key != key)
            return false;

        for (int i = 0; i <= level; i++) {
            if (update[i]->next[i] != cur)
                break;
            update[i]->next[i] = cur->next[i];
        }
        delete cur;

        // drop empty top lanes
        while (level > 0 && !head->next[level])
            level--;
        return true;
    }

    /**
     * Prints every level, top lane first.
     */
    void display() const {
        for (int i = level; i >= 0; i--) {
            cout << "Level " << i << ":";
            for (Node *n = head->next[i]; n; n = n->next[i])
                cout << " " << n->key;
            cout << "\n";
        }
    }
};

int main() {
    srand(time(nullptr));
    SkipList sl;

    for (int k : {3, 6, 7, 9, 12, 19, 17, 26, 21, 25})
        sl.insert(k);

    sl.display();
    cout << "Search 19: " << (sl.search(19) ? "found" : "not found") << "\n";
    cout << "Search 15: " << (sl.search(15) ? "found" : "not found") << "\n";

    sl.remove(19);
    cout << "After deleting 19:\n";
    sl.display();
    cout << "Search 19: " << (sl.search(19) ? "found" : "not found") << "\n";
    return 0;
}
