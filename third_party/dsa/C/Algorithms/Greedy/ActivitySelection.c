// Activity Selection Problem, classic interval scheduling.
// Given a bunch of activities each with a start/finish time, pick the
// largest set that don't overlap. Sorting by finish time and always
// grabbing the next activity that starts after your last pick is
// provably optimal here - O(n log n) thanks to the sort.
#include <stdio.h>
#include <stdlib.h>

struct Activity {
  int start, finish;
};

// Finish earliest first. For equal finishes, start earliest first so
// a zero-length activity can follow another one that ends at that time.
int compareActivities(const void *a, const void *b) {
  const struct Activity *x = a, *y = b;
  if (x->finish != y->finish)
    return x->finish < y->finish ? -1 : 1;
  return (x->start > y->start) - (x->start < y->start);
}

void activitySelection(struct Activity activities[], int n) {
  if (n <= 0) {
    printf("No activities.\n");
    return;
  }
  qsort(activities, n, sizeof(struct Activity), compareActivities);

  // the earliest-finishing activity is always safe to take first
  printf("Selected activities:\n");
  printf("(%d, %d)\n", activities[0].start, activities[0].finish);
  int lastFinish = activities[0].finish;

  // walk the rest in finish-time order, only keep ones that start
  // after (or exactly when) the last one we kept ends
  for (int i = 1; i < n; i++) {
    if (activities[i].start >= lastFinish) {
      printf("(%d, %d)\n", activities[i].start, activities[i].finish);
      lastFinish = activities[i].finish;
    }
  }
}

int main() {
  struct Activity activities[] = {{1, 2}, {3, 4}, {0, 6}, {5, 7}, {8, 9}, {5, 9}};
  int n = sizeof(activities) / sizeof(activities[0]);

  activitySelection(activities, n);
  return 0;
}
