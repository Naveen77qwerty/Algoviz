// QuickHull - finds the convex hull of a set of points, divide-and-conquer
// style (basically the 2D geometry cousin of quicksort). Start with the
// two extreme points (min/max x), which are guaranteed to be on the hull,
// then recursively find the point farthest from the line on each side and
// split again. Average case O(n log n), worst case O(n^2) like quicksort.
#include <stdio.h>
#include <stdlib.h>

struct Point {
  int x, y;
};

// cross product sign tells us which side of line p1->p2 the point p is on
int sideOfLine(struct Point p1, struct Point p2, struct Point p) {
  int val = (p.y - p1.y) * (p2.x - p1.x) - (p2.y - p1.y) * (p.x - p1.x);
  if (val > 0)
    return 1;
  if (val < 0)
    return -1;
  return 0;
}

// same cross product, just unsigned - bigger value means farther from the line
int distanceFromLine(struct Point p1, struct Point p2, struct Point p) {
  int val = (p.y - p1.y) * (p2.x - p1.x) - (p2.y - p1.y) * (p.x - p1.x);
  return val < 0 ? -val : val;
}

// finds hull points on one "side" of the line p1-p2. Any point strictly
// outside the triangle formed by p1, p2 and the farthest point can't be
// on the hull, which is why we only ever recurse on points still on the
// given side - that's what keeps this from degenerating into checking everything.
void findHull(struct Point points[], int n, struct Point p1, struct Point p2, int side, struct Point hull[], int *hullSize) {
  int farthestIndex = -1;
  int maxDist = 0;

  for (int i = 0; i < n; i++) {
    if (sideOfLine(p1, p2, points[i]) == side) {
      int dist = distanceFromLine(p1, p2, points[i]);
      if (dist > maxDist) {
        maxDist = dist;
        farthestIndex = i;
      }
    }
  }

  // nobody out here means p1-p2 is itself a hull edge, so p2 belongs to the hull
  if (farthestIndex == -1) {
    hull[*hullSize] = p2;
    (*hullSize)++;
    return;
  }

  // the farthest point definitely belongs to the hull, and it splits the
  // outer region into two smaller triangles we still need to check -
  // flipping the side sign is because we're now looking outward from the new edges
  struct Point farthest = points[farthestIndex];
  findHull(points, n, p1, farthest, -sideOfLine(p1, farthest, p2), hull, hullSize);
  findHull(points, n, farthest, p2, -sideOfLine(farthest, p2, p1), hull, hullSize);
}

void quickHull(struct Point points[], int n) {
  if (n < 3) {
    printf("Convex hull requires at least 3 points\n");
    return;
  }

  // the leftmost and rightmost points are always on the hull - they
  // anchor the initial dividing line
  int minIndex = 0, maxIndex = 0;
  for (int i = 1; i < n; i++) {
    if (points[i].x < points[minIndex].x)
      minIndex = i;
    if (points[i].x > points[maxIndex].x)
      maxIndex = i;
  }

  struct Point minPoint = points[minIndex];
  struct Point maxPoint = points[maxIndex];

  struct Point hull[n];
  int hullSize = 0;

  // process both sides of the min-max line separately (upper hull, lower hull)
  findHull(points, n, minPoint, maxPoint, 1, hull, &hullSize);
  findHull(points, n, maxPoint, minPoint, 1, hull, &hullSize);

  printf("Convex Hull:\n");
  for (int i = 0; i < hullSize; i++)
    printf("(%d, %d)\n", hull[i].x, hull[i].y);
}

int main() {
  struct Point points[] = {{0, 3}, {1, 1}, {2, 2}, {4, 4}, {0, 0}, {1, 2}, {3, 1}, {3, 3}};
  int n = sizeof(points) / sizeof(points[0]);

  quickHull(points, n);
  return 0;
}
