// Binary Space Partitioning (BSP) Tree, 2D version.
// Pick a line segment as a "splitter". Its infinite line cuts the plane
// into a front half-space and a back half-space; every other segment goes
// to one side, and a segment that crosses the line is cut in two. Recurse
// on each side. The result is a tree where, for any viewpoint, you can
// visit the geometry strictly back-to-front (painter's algorithm) just by
// deciding at each node which side the viewer is on - the classic trick
// behind Doom's renderer.
// Build is O(n^2) worst case; a back-to-front walk is O(n) per viewpoint.
#include <cstdio>
#include <iostream>
#include <vector>
using namespace std;

const double EPS = 1e-9;

/** A 2D line segment with a name for display. */
struct Segment {
    double x1, y1, x2, y2;
    char name;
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
double side(const Segment &s, double x, double y) {
    return (s.x2 - s.x1) * (y - s.y1) - (s.y2 - s.y1) * (x - s.x1);
}

/** BSP tree node: a splitter segment plus the front and back subtrees. */
struct BSPNode {
    Segment seg;  // the splitter
    BSPNode *front = nullptr, *back = nullptr;
    BSPNode(Segment seg) : seg(seg) {}
    // it owns its children, so a copy would free them a second time
    BSPNode(const BSPNode &) = delete;
    BSPNode &operator=(const BSPNode &) = delete;
    ~BSPNode() {
        delete front;
        delete back;
    }
};

/**
 * Recursively builds the tree: first segment is the splitter, the others go
 * front or back (straddlers are cut in two).
 *
 * @param segs segments to partition
 * @return root of the BSP tree, or NULL when there are no segments
 */
BSPNode *build(const vector<Segment> &segs) {
    if (segs.empty())
        return nullptr;

    BSPNode *node = new BSPNode(segs[0]);
    vector<Segment> frontList, backList;

    for (size_t i = 1; i < segs.size(); i++) {
        const Segment &s = segs[i];
        double d1 = side(node->seg, s.x1, s.y1);
        double d2 = side(node->seg, s.x2, s.y2);

        if (d1 >= -EPS && d2 >= -EPS) {
            frontList.push_back(s);  // also catches segments lying on the splitter
        } else if (d1 <= EPS && d2 <= EPS) {
            backList.push_back(s);
        } else {  // straddles: cut at the line, one piece goes each way
            double t = d1 / (d1 - d2);  // how far along s the crossing is
            double ix = s.x1 + t * (s.x2 - s.x1);
            double iy = s.y1 + t * (s.y2 - s.y1);
            Segment a = {s.x1, s.y1, ix, iy, s.name};
            Segment b = {ix, iy, s.x2, s.y2, s.name};
            if (d1 > 0) {
                frontList.push_back(a);
                backList.push_back(b);
            } else {
                backList.push_back(a);
                frontList.push_back(b);
            }
        }
    }

    node->front = build(frontList);
    node->back = build(backList);
    return node;
}

/**
 * Prints one segment.
 *
 * @param s segment to print
 */
void printSegment(const Segment &s) {
    printf("  %c (%.1f,%.1f)->(%.1f,%.1f)\n", s.name, s.x1, s.y1, s.x2, s.y2);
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
void backToFront(const BSPNode *node, double vx, double vy) {
    if (!node)
        return;
    if (side(node->seg, vx, vy) >= 0) {  // viewer in front, so back is farther
        backToFront(node->back, vx, vy);
        printSegment(node->seg);
        backToFront(node->front, vx, vy);
    } else {
        backToFront(node->front, vx, vy);
        printSegment(node->seg);
        backToFront(node->back, vx, vy);
    }
}

int main() {
    vector<Segment> walls = {
        {0, 0, 10, 0, 'A'},   // splitter: the line y = 0, front is y > 0
        {2, 2, 8, 2, 'B'},    // in front
        {1, -3, 9, -3, 'C'},  // behind
        {5, -4, 5, 4, 'D'},   // crosses y = 0, gets split
    };
    BSPNode *root = build(walls);

    cout << "Draw order viewed from (5, 6):\n";
    backToFront(root, 5, 6);
    cout << "Draw order viewed from (5, -6):\n";
    backToFront(root, 5, -6);

    delete root;
    return 0;
}
