// Activity Selection - classic interval scheduling.
// Sort everything by finish time and greedily keep any activity that
// starts after (or when) the last one picked ends. Picking whichever
// activity frees up the room soonest always leaves the most room for
// what's left, so this greedy choice is provably optimal. O(n log n),
// dominated by the sort.
#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;

struct Activity {
    int start, finish;
};

void activitySelection(vector<Activity> &activities) {
    if (activities.empty()) {
        cout << "No activities." << endl;
        return;
    }

    // At equal finishes, a zero-length activity can follow one that starts earlier.
    sort(activities.begin(), activities.end(), [](const Activity &a, const Activity &b) {
        return a.finish != b.finish ? a.finish < b.finish : a.start < b.start;
    });

    cout << "Selected activities:" << endl;
    cout << "(" << activities[0].start << ", " << activities[0].finish << ")" << endl;
    int lastFinish = activities[0].finish;

    // only take an activity if it doesn't overlap with whatever we just picked
    for (size_t i = 1; i < activities.size(); i++) {
        if (activities[i].start >= lastFinish) {
            cout << "(" << activities[i].start << ", " << activities[i].finish << ")" << endl;
            lastFinish = activities[i].finish;
        }
    }
}

int main() {
    vector<Activity> activities = {{1, 2}, {3, 4}, {0, 6}, {5, 7}, {8, 9}, {5, 9}};

    activitySelection(activities);
    return 0;
}
