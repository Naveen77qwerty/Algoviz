// Coin Change (minimum coins) - other ways to solve it (the existing
// CoinChange.cpp is the bottom-up table).
//   top-down : recursion with a memo table; minCoins(a) = 1 + min over
//              coins of minCoins(a - coin).
//   BFS      : treat each amount as a graph node and each coin as an edge
//              to (amount - coin). The first time BFS reaches 0 it has used
//              the fewest edges = fewest coins.
// All O(amount * coins).
#include <iostream>
#include <queue>
#include <vector>
using namespace std;

const int UNSOLVED = -2;
const int IMPOSSIBLE = -1;

/**
 * Fewest coins to make an amount, via memoised recursion. Time O(amount *
 * coins), space O(amount).
 *
 * @param coins coin denominations
 * @param amount amount still to make
 * @param memo memo table indexed by amount (UNSOLVED means not computed yet)
 * @return minimum coin count, or -1 if the amount cannot be made
 */
int topDown(const vector<int> &coins, int amount, vector<int> &memo) {
    if (amount == 0)
        return 0;
    if (amount < 0)
        return IMPOSSIBLE;
    if (static_cast<size_t>(amount) >= memo.size())
        return IMPOSSIBLE;
    if (memo[amount] != UNSOLVED)
        return memo[amount];

    int best = IMPOSSIBLE;
    for (int coin : coins) {
        if (coin <= 0)
            continue;
        int sub = topDown(coins, amount - coin, memo);
        if (sub != IMPOSSIBLE && (best == IMPOSSIBLE || sub + 1 < best))
            best = sub + 1;
    }
    return memo[amount] = best;
}

/**
 * Fewest coins to make an amount, via breadth-first search over amounts (each
 * coin is an edge). Time O(amount * coins), space O(amount).
 *
 * @param coins coin denominations
 * @param amount amount to make
 * @return minimum coin count, or -1 if the amount cannot be made
 */
int bfs(const vector<int> &coins, int amount) {
    if (amount < 0)
        return IMPOSSIBLE;
    if (amount == 0)
        return 0;

    vector<int> dist(amount + 1, -1);
    queue<int> q;
    q.push(amount);
    dist[amount] = 0;

    while (!q.empty()) {
        int cur = q.front();
        q.pop();
        for (int coin : coins) {
            if (coin <= 0)
                continue;
            int next = cur - coin;
            if (next < 0 || dist[next] != -1)
                continue;
            dist[next] = dist[cur] + 1;
            if (next == 0)
                return dist[next];
            q.push(next);
        }
    }
    return IMPOSSIBLE;
}

int main() {
    vector<int> coins = {1, 5, 6, 9};

    for (int amount : {11, 13, 3, 0}) {
        vector<int> memo(amount + 1, UNSOLVED);
        cout << "Amount " << amount << " -> top-down: " << topDown(coins, amount, memo)
             << ", BFS: " << bfs(coins, amount) << "\n";
    }

    cout << "Amount 3 with {5,10} -> BFS: " << bfs({5, 10}, 3) << " (impossible)\n";
    return 0;
}
