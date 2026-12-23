// Binary Space Partitioning (BSP) Tree, 2D version.
// Pick a line segment as a "splitter". Its infinite line cuts the plane
// into a front half-space and a back half-space; every other segment goes
// to one side, and a segment that crosses the line is cut in two. Recurse
// on each side. The result is a tree where, for any viewpoint, you can
// visit the geometry strictly back-to-front (painter's algorithm) just by
// deciding at each node which side the viewer is on - the classic trick
// behind Doom's renderer.
// Build is O(n^2) worst case; a back-to-front walk is O(n) per viewpoint.
#include <stdio.h>
#include <stdlib.h>

#define EPS 1e-9

/** A 2D line segment with a name for display. */
struct Segment {
  double x1, y1, x2, y2;
  char name;
};

/** BSP tree node: a splitter segment plus the front and back subtrees. */
struct BSPNode {
  struct Segment seg;  // the splitter
  struct BSPNode *front, *back;
};

/**
 * Which side of the directed splitter line a point lies on (sign of the cross
 * product).
 * > 0: point is on the left of the directed segment (we call that "front") <
 * 0: on the right ("back"); 0: on the line
 *
 * @param s the segment/splitter
 * @param x point x
 * @param y point y
 * @return > 0 front (left), < 0 back (right), 0 on the line
 */
double side(struct Segment *s, double x, double y) {
  return (s->x2 - s->x1) * (y - s->y1) - (s->y2 - s->y1) * (x - s->x1);
}

/**
 * Point where a straddling segment crosses the splitter's line.
 * intersection of segment `s` with the infinite line through `splitter` (only
 * called when s straddles that line); fills in the cut point
 *
 * @param splitter segment defining the line
 * @param s segment that straddles it
 * @param ix receives x of the crossing
 * @param iy receives y of the crossing
 */
void intersection(struct Segment *splitter, struct Segment *s, double *ix, double *iy) {
  double d1 = side(splitter, s->x1, s->y1);
  double d2 = side(splitter, s->x2, s->y2);
  double t = d1 / (d1 - d2);  // how far along s the crossing is
  *ix = s->x1 + t * (s->x2 - s->x1);
  *iy = s->y1 + t * (s->y2 - s->y1);
}

/**
 * Recursively builds the tree: first segment is the splitter, the others go
 * front or back (straddlers are cut in two).
 *
 * @param segs segments to partition
 * @param n number of segments
 * @return root of the BSP tree, or NULL when there are no segments
 */
struct BSPNode *build(struct Segment segs[], int n) {
  if (n == 0)
    return NULL;

  struct BSPNode *node = malloc(sizeof(struct BSPNode));
  node->seg = segs[0];

  // each segment contributes at most one piece per side, and a straddler
  // contributes one to each, so 2n slots per side is plenty
  struct Segment *frontList = malloc(2 * n * sizeof(struct Segment));
  struct Segment *backList = malloc(2 * n * sizeof(struct Segment));
  int nf = 0, nb = 0;

  for (int i = 1; i < n; i++) {
    struct Segment s = segs[i];
    double d1 = side(&node->seg, s.x1, s.y1);
    double d2 = side(&node->seg, s.x2, s.y2);

    if (d1 >= -EPS && d2 >= -EPS) {
      frontList[nf++] = s;  // also catches segments lying on the splitter
    } else if (d1 <= EPS && d2 <= EPS) {
      backList[nb++] = s;
    } else {  // straddles: cut at the line, one piece goes each way
      double ix, iy;
      intersection(&node->seg, &s, &ix, &iy);
      struct Segment a = {s.x1, s.y1, ix, iy, s.name};
      struct Segment b = {ix, iy, s.x2, s.y2, s.name};
      if (d1 > 0) {
        frontList[nf++] = a;
        backList[nb++] = b;
      } else {
        backList[nb++] = a;
        frontList[nf++] = b;
      }
    }
  }

  node->front = build(frontList, nf);
  node->back = build(backList, nb);
  free(frontList);
  free(backList);
  return node;
}

/**
 * Visits segments farthest-first as seen from the viewpoint (painter's
 * algorithm). O(n).
 * painter's order: far side first, then this wall, then the near side
 *
 * @param node current tree node
 * @param vx viewer x
 * @param vy viewer y
 */
void backToFront(struct BSPNode *node, double vx, double vy) {
  if (!node)
    return;
  if (side(&node->seg, vx, vy) >= 0) {  // viewer in front, so back is farther
    backToFront(node->back, vx, vy);
    printf("  %c (%.1f,%.1f)->(%.1f,%.1f)\n", node->seg.name, node->seg.x1,
           node->seg.y1, node->seg.x2, node->seg.y2);
    backToFront(node->front, vx, vy);
  } else {
    backToFront(node->front, vx, vy);
    printf("  %c (%.1f,%.1f)->(%.1f,%.1f)\n", node->seg.name, node->seg.x1,
           node->seg.y1, node->seg.x2, node->seg.y2);
    backToFront(node->back, vx, vy);
  }
}

/**
 * Frees the tree: both subtrees, then the node.
 *
 * @param node root of the (sub)tree, may be NULL
 */
void freeTree(struct BSPNode *node) {
  if (!node)
    return;
  freeTree(node->front);
  freeTree(node->back);
  free(node);
}

int main() {
  struct Segment walls[] = {
      {0, 0, 10, 0, 'A'},  // splitter: the line y = 0, front is y > 0
      {2, 2, 8, 2, 'B'},   // in front
      {1, -3, 9, -3, 'C'}, // behind
      {5, -4, 5, 4, 'D'},  // crosses y = 0, gets split
  };
  struct BSPNode *root = build(walls, 4);

  printf("Draw order viewed from (5, 6):\n");
  backToFront(root, 5, 6);
  printf("Draw order viewed from (5, -6):\n");
  backToFront(root, 5, -6);
  freeTree(root);
  return 0;
}
