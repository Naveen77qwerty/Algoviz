// QuickHull - finds the convex hull of a point set using the same
// divide-and-conquer spirit as quicksort: pick two "pivot" points, split
// everything by which side of the line they're on, keep only the point
// farthest from the line on each side and recurse. Average O(n log n),
// worst case O(n^2) like quicksort's bad-pivot case.
#include <iostream>
#include <vector>
using namespace std;

struct Point {
    int x, y;
};

// sign of the cross product tells us which side of line p1->p2 the
// point p sits on: positive = left, negative = right, zero = on the line
int sideOfLine(Point p1, Point p2, Point p) {
    int val = (p.y - p1.y) * (p2.x - p1.x) - (p2.y - p1.y) * (p.x - p1.x);
    if (val > 0)
        return 1;
    if (val < 0)
        return -1;
    return 0;
}

// unnormalized distance (no need to divide by line length since we only
// ever compare distances against each other, not use the actual value)
int distanceFromLine(Point p1, Point p2, Point p) {
    int val = (p.y - p1.y) * (p2.x - p1.x) - (p2.y - p1.y) * (p.x - p1.x);
    return val < 0 ? -val : val;
}

// recursively finds hull points that lie strictly on `side` of line p1->p2
void findHull(vector<Point> &points, Point p1, Point p2, int side, vector<Point> &hull) {
    int farthestIndex = -1;
    int maxDist = 0;

    // among points on this side of the line, the farthest one is
    // guaranteed to be on the hull - everything else is either inside
    // the triangle it forms or gets picked up by a deeper recursive call
    for (size_t i = 0; i < points.size(); i++) {
        if (sideOfLine(p1, p2, points[i]) == side) {
            int dist = distanceFromLine(p1, p2, points[i]);
            if (dist > maxDist) {
                maxDist = dist;
                farthestIndex = i;
            }
        }
    }

    // nobody out here, so p2 itself is a hull vertex - base case
    if (farthestIndex == -1) {
        hull.push_back(p2);
        return;
    }

    // the farthest point splits the remaining search into two smaller
    // triangles - recurse on both edges of the new triangle
    Point farthest = points[farthestIndex];
    findHull(points, p1, farthest, -sideOfLine(p1, farthest, p2), hull);
    findHull(points, farthest, p2, -sideOfLine(farthest, p2, p1), hull);
}

void quickHull(vector<Point> &points) {
    if (points.size() < 3) {
        cout << "Convex hull requires at least 3 points" << endl;
        return;
    }

    // the extreme-x points are always on the hull, so they make a safe
    // starting line to split the rest of the set against
    size_t minIndex = 0, maxIndex = 0;
    for (size_t i = 1; i < points.size(); i++) {
        if (points[i].x < points[minIndex].x)
            minIndex = i;
        if (points[i].x > points[maxIndex].x)
            maxIndex = i;
    }

    Point minPoint = points[minIndex];
    Point maxPoint = points[maxIndex];

    vector<Point> hull;

    // one call handles points above the line, the other handles points below
    findHull(points, minPoint, maxPoint, 1, hull);
    findHull(points, maxPoint, minPoint, 1, hull);

    cout << "Convex Hull:" << endl;
    for (Point &p : hull)
        cout << "(" << p.x << ", " << p.y << ")" << endl;
}

int main() {
    vector<Point> points = {{0, 3}, {1, 1}, {2, 2}, {4, 4}, {0, 0}, {1, 2}, {3, 1}, {3, 3}};

    quickHull(points);
    return 0;
}
