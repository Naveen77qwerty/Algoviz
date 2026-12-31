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
// (in long long: two differences of ints multiplied can overflow an int)
int sideOfLine(Point p1, Point p2, Point p) {
    long long val = ((long long)p.y - p1.y) * ((long long)p2.x - p1.x) - ((long long)p2.y - p1.y) * ((long long)p.x - p1.x);
    if (val > 0)
        return 1;
    if (val < 0)
        return -1;
    return 0;
}

// unnormalized distance (no need to divide by line length since we only
// ever compare distances against each other, not use the actual value)
long long distanceFromLine(Point p1, Point p2, Point p) {
    long long val = ((long long)p.y - p1.y) * ((long long)p2.x - p1.x) - ((long long)p2.y - p1.y) * ((long long)p.x - p1.x);
    return val < 0 ? -val : val;
}

// how far along the line p1->p2 the point p is (a dot product, unscaled)
long long alongLine(Point p1, Point p2, Point p) {
    return ((long long)p.x - p1.x) * ((long long)p2.x - p1.x) + ((long long)p.y - p1.y) * ((long long)p2.y - p1.y);
}

// recursively finds hull points that lie strictly on `side` of line p1->p2
void findHull(vector<Point> &points, Point p1, Point p2, int side, vector<Point> &hull) {
    int farthestIndex = -1;
    long long maxDist = 0;

    // among points on this side of the line, the farthest one is
    // guaranteed to be on the hull - everything else is either inside
    // the triangle it forms or gets picked up by a deeper recursive call
    // of points just as far, the one nearest p1 along the line: they lie on
    // a line parallel to p1-p2, and only its two ends are corners of the hull
    for (size_t i = 0; i < points.size(); i++) {
        if (sideOfLine(p1, p2, points[i]) == side) {
            long long dist = distanceFromLine(p1, p2, points[i]);
            if (dist > maxDist ||
                (dist == maxDist && farthestIndex != -1 &&
                 alongLine(p1, p2, points[i]) < alongLine(p1, p2, points[farthestIndex]))) {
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
    // of several with the same x: the lowest leftmost and the highest
    // rightmost, which are corners (the rest of that side is a straight edge)
    for (size_t i = 1; i < points.size(); i++) {
        if (points[i].x < points[minIndex].x || (points[i].x == points[minIndex].x && points[i].y < points[minIndex].y))
            minIndex = i;
        if (points[i].x > points[maxIndex].x || (points[i].x == points[maxIndex].x && points[i].y > points[maxIndex].y))
            maxIndex = i;
    }

    Point minPoint = points[minIndex];
    Point maxPoint = points[maxIndex];

    // every point the same: the hull is that one point
    if (minPoint.x == maxPoint.x && minPoint.y == maxPoint.y) {
        cout << "Convex Hull:" << endl << "(" << minPoint.x << ", " << minPoint.y << ")" << endl;
        return;
    }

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
