// Closest Pair of Points, the divide-and-conquer way.
// Brute force checking every pair is O(n^2); this splits the points by
// x-coordinate, solves each half recursively, then only has to check a
// thin vertical "strip" around the dividing line for cross-boundary
// pairs that might beat both halves. Ends up O(n log n).
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>

typedef struct {
  float x, y;
} Point;

int compareX(const void *a, const void *b) {
  Point *p1 = (Point *)a;
  Point *p2 = (Point *)b;
  return (p1->x > p2->x) - (p1->x < p2->x);
}

int compareY(const void *a, const void *b) {
  Point *p1 = (Point *)a;
  Point *p2 = (Point *)b;
  return (p1->y > p2->y) - (p1->y < p2->y);
}

float dist(Point p1, Point p2) {
  return sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}

// plain O(n^2) scan - only ever called on tiny slices (n <= 3) where
// the overhead of recursion wouldn't be worth it
float bruteForce(Point points[], int n) {
  float min = FLT_MAX;

  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      float d = dist(points[i], points[j]);
      if (d < min) {
        min = d;
      }
    }
  }

  return min;
}

float min(float a, float b) {
  return a < b ? a : b;
}

// checks the strip of points within distance d of the dividing line.
// sorting by y first means once (strip[j].y - strip[i].y) >= min we can
// stop the inner loop early - a geometric argument bounds how many
// points can be packed in a d x 2d box, so this is effectively O(n) not O(n^2).
float stripClosest(Point strip[], int size, float d) {
  float min = d;

  qsort(strip, size, sizeof(Point), compareY);

  for (int i = 0; i < size; i++) {
    for (int j = i + 1; j < size && (strip[j].y - strip[i].y) < min; j++) {
      float distance = dist(strip[i], strip[j]);
      if (distance < min) {
        min = distance;
      }
    }
  }

  return min;
}

float closestUtil(Point points[], int n) {
  // base case, small enough that brute force is cheaper than recursing
  if (n <= 3) {
    return bruteForce(points, n);
  }

  int mid = n / 2;
  Point midPoint = points[mid];

  // solve left half and right half independently
  float dl = closestUtil(points, mid);
  float dr = closestUtil(points + mid, n - mid);
  float d = min(dl, dr);

  // now build the strip: any point within d of the split line could
  // form a closer pair straddling the boundary
  Point strip[n];
  int j = 0;
  for (int i = 0; i < n; i++) {
    if (fabs(points[i].x - midPoint.x) < d) {
      strip[j++] = points[i];
    }
  }

  return min(d, stripClosest(strip, j, d));
}

float closestPair(Point points[], int n) {
  // sorting by x up front is what lets us split cleanly by index later
  qsort(points, n, sizeof(Point), compareX);
  return closestUtil(points, n);
}

int main() {
  Point points[] = {{2, 3}, {12, 30}, {40, 50}, {5, 1}, {12, 10}, {3, 4}};
  int n = sizeof(points) / sizeof(points[0]);

  printf("The smallest distance is %.4f\n", closestPair(points, n));

  return 0;
}
