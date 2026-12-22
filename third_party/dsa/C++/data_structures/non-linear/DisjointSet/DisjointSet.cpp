// Disjoint Set (Union-Find) as a standalone data structure.
// Tracks a collection of non-overlapping sets. Each set is a tree whose
// root is its representative.
//   find  - walk up to the root; path compression re-points every vertex
//           on the way directly at the root so later finds are near O(1).
//   union - attach the shorter tree under the taller one (union by rank).
// With both tricks the cost per operation is O(alpha(n)), effectively
// constant (alpha is the inverse Ackermann function).
#include <iostream>
#include <vector>
using namespace std;

/** Union-Find over the elements 0..n-1 with path compression and union by rank. */
class DisjointSet {
    vector<int> parent, rank_;
    int sets;  // number of separate sets currently

public:
    DisjointSet(int n) : parent(n), rank_(n, 0), sets(n) {
        for (int i = 0; i < n; i++)
            parent[i] = i;  // everyone starts as their own set
    }

    /**
     * Returns the representative of x's set, compressing the path on the way.
     * Amortised O(alpha(n)).
     *
     * @param x element to look up
     * @return root of x's tree
     */
    int find(int x) {
        if (parent[x] != x)
            parent[x] = find(parent[x]);  // path compression
        return parent[x];
    }

    /**
     * Merges the sets containing x and y (union by rank).
     * returns true if a merge happened, false if they were already together
     *
     * @param x element in the first set
     * @param y element in the second set
     * @return true if two different sets were merged
     */
    bool unite(int x, int y) {
        int rx = find(x), ry = find(y);
        if (rx == ry)
            return false;

        if (rank_[rx] < rank_[ry]) {
            parent[rx] = ry;
        } else if (rank_[rx] > rank_[ry]) {
            parent[ry] = rx;
        } else {
            parent[ry] = rx;
            rank_[rx]++;
        }
        sets--;
        return true;
    }

    /**
     * Tells whether x and y are in the same set.
     *
     * @param x first element
     * @param y second element
     * @return true if they share a representative
     */
    bool connected(int x, int y) { return find(x) == find(y); }

    /**
     * Number of separate sets currently.
     *
     * @return set count
     */
    int count() const { return sets; }
};

int main() {
    DisjointSet ds(8);
    cout << "Initial sets: " << ds.count() << "\n";

    ds.unite(0, 1);
    ds.unite(2, 3);
    ds.unite(1, 3);  // now {0,1,2,3}
    ds.unite(5, 6);

    cout << "Sets after unions: " << ds.count() << "\n";
    cout << "0 and 2 connected? " << (ds.connected(0, 2) ? "yes" : "no") << "\n";
    cout << "0 and 5 connected? " << (ds.connected(0, 5) ? "yes" : "no") << "\n";
    cout << "Union 0,3 again merges? " << (ds.unite(0, 3) ? "yes" : "no") << "\n";
    return 0;
}
