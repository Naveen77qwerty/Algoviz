// Fractional Knapsack - unlike 0/1 knapsack, you're allowed to take a
// partial item, which is exactly what makes greedy work here: sort by
// value-per-unit-weight and grab as much of the best ratio as you can
// fit, then move down the list. No DP needed, no backtracking - once
// you can slice items, the greedy ratio order is always optimal.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

struct Item {
    int weight, value;
};

double fractionalKnapsack(vector<Item> &items, int capacity) {
    // best "bang for the buck" first
    sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
        return (double)a.value / a.weight > (double)b.value / b.weight;
    });

    double totalValue = 0;
    int remaining = capacity;

    for (size_t i = 0; i < items.size() && remaining > 0; i++) {
        if (items[i].weight <= remaining) {
            // whole item fits, take all of it
            totalValue += items[i].value;
            remaining -= items[i].weight;
        } else {
            // only room for a fraction - take that fraction of the value too
            totalValue += items[i].value * ((double)remaining / items[i].weight);
            remaining = 0;
        }
    }

    return totalValue;
}

int main() {
    vector<Item> items = {{10, 60}, {20, 100}, {30, 120}};
    int capacity = 50;

    cout << "Maximum value: " << fractionalKnapsack(items, capacity) << endl;
    return 0;
}
