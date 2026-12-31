// Greedy coin change: always grab as many of the largest coin as fit,
// then move to the next smaller one. This only gives the *minimum*
// number of coins for "nice" denomination sets like standard currency
// (1, 2, 5, 10, 20, 50, 100) - for arbitrary denominations greedy can
// give a suboptimal or even wrong answer, that's what the DP version
// of coin change is for.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

void coinChange(vector<int> &coins, int amount) {
    sort(coins.begin(), coins.end(), greater<int>());

    cout << "Coins used:" << endl;
    int coinCount = 0;

    // for each denomination, keep using it while it still fits in what's left
    for (size_t i = 0; i < coins.size() && amount > 0; i++) {
        if (coins[i] <= 0)
            continue;
        while (coins[i] <= amount) {
            amount -= coins[i];
            cout << coins[i] << endl;
            coinCount++;
        }
    }

    // leftover amount means no combination of these coins adds up exactly
    if (amount > 0)
        cout << "No solution with given denominations" << endl;
    else
        cout << "Total coins: " << coinCount << endl;
}

int main() {
    vector<int> coins = {1, 2, 5, 10, 20, 50, 100};
    int amount = 93;

    coinChange(coins, amount);
    return 0;
}
