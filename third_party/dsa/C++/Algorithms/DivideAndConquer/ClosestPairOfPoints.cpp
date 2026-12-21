// Closest Pair of Points via divide and conquer.
// Brute force checking every pair is O(n^2); splitting the point set in
// half, solving each side recursively, then checking only a thin strip
// around the dividing line for cross-boundary pairs gets this down to
// O(n log n).
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <climits>
#include <cfloat>
using namespace std;

struct Point {
  float x, y;
};

bool compareX(const Point &p1, const Point &p2) {
  return p1.x < p2.x;
}

bool compareY(const Point &p1, const Point &p2) {
  return p1.y < p2.y;
}

float dist(Point p1, Point p2) {
  return sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}

// O(n^2) pairwise check - only ever called on tiny (<=3 point) slices
// where the recursion bottoms out, so the quadratic cost doesn't matter.
float bruteForce(vector<Point> &points, int n) {
  float minDist = FLT_MAX;

  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      minDist = min(minDist, dist(points[i], points[j]));
    }
  }

  return minDist;
}

// Points here are already within `d` of the vertical dividing line, so
// the only pairs worth checking are close together in y too. Sorting by
// y and breaking out once the y-gap exceeds minDist keeps the inner loop
// short - it can be shown at most 7 points ever get compared per point.
float stripClosest(vector<Point> &strip, float d) {
  float minDist = d;

  sort(strip.begin(), strip.end(), compareY);

  for (size_t i = 0; i < strip.size(); i++) {
    for (size_t j = i + 1; j < strip.size() && (strip[j].y - strip[i].y) < minDist; j++) {
      minDist = min(minDist, dist(strip[i], strip[j]));
    }
  }

  return minDist;
}

// points[] must already be sorted by x before this is called - that's
// what lets us split on the midpoint's x-coordinate and know everything
// left of it belongs to the left half.
float closestUtil(vector<Point> &points, int left, int n) {
  // small enough that brute force is cheaper than the recursive overhead
  if (n <= 3) {
    vector<Point> sub(points.begin() + left, points.begin() + left + n);
    return bruteForce(sub, n);
  }

  int mid = n / 2;
  Point midPoint = points[left + mid];

  // best distance found purely within each half
  float dl = closestUtil(points, left, mid);
  float dr = closestUtil(points, left + mid, n - mid);
  float d = min(dl, dr);

  // the only way a cross-half pair could beat `d` is if both points sit
  // within `d` of the dividing line - so that's the only region worth
  // scanning left in the strip
  vector<Point> strip;
  for (int i = left; i < left + n; i++) {
    if (fabs(points[i].x - midPoint.x) < d) {
      strip.push_back(points[i]);
    }
  }

  return min(d, stripClosest(strip, d));
}

float closestPair(vector<Point> points) {
  sort(points.begin(), points.end(), compareX);
  return closestUtil(points, 0, points.size());
}

int main() {
  vector<Point> points = {{2, 3}, {12, 30}, {40, 50}, {5, 1}, {12, 10}, {3, 4}};

  cout << "The smallest distance is " << closestPair(points) << endl;

  return 0;
}
