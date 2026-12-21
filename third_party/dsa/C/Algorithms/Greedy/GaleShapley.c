// Gale-Shapley algorithm for the Stable Marriage Problem.
// Given N men and N women, each with a ranked preference list of the
// other side, this finds a matching where no man-woman pair would both
// rather be with each other than with their assigned partner (a "stable"
// matching). Men propose, women accept/reject/upgrade - runs in O(N^2).
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define N 4

// prefer[] packs both preference tables into one array: rows 0..N-1 are
// each man's ranked list of women, rows N..2N-1 are each woman's ranked
// list of men. This checks whether woman w ranks m1 above m, which is
// what decides if she should dump her current partner for a new suitor.
bool wPrefersM1OverM(int prefer[2 * N][N], int w, int m, int m1) {
  for (int i = 0; i < N; i++) {
    if (prefer[N + w][i] == m1) {
      return true;
    }
    if (prefer[N + w][i] == m) {
      return false;
    }
  }
  return false;
}

void stableMarriage(int prefer[2 * N][N]) {
  int wPartner[N];      // wPartner[woman] = man she's currently matched to, -1 if none
  bool mFree[N] = {false};  // mFree[man] = true once he has a partner

  memset(wPartner, -1, sizeof(wPartner));
  int freeCount = N;

  // Keep going until every man has a match.
  while (freeCount > 0) {
    // Grab any man who's still unmatched.
    int m;
    for (m = 0; m < N; m++) {
      if (mFree[m] == false) {
        break;
      }
    }

    // He proposes down his preference list until someone says yes.
    for (int i = 0; i < N && mFree[m] == false; i++) {
      int w = prefer[m][i];

      if (wPartner[w] == -1) {
        // She's single, so she accepts.
        wPartner[w] = m;
        mFree[m] = true;
        freeCount--;
      } else {
        // She's taken - she only swaps if she prefers this new guy
        // over her current partner.
        int m1 = wPartner[w];

        if (wPrefersM1OverM(prefer, w, m, m1) == false) {
          wPartner[w] = m;
          mFree[m] = true;
          mFree[m1] = false;  // her old partner is back on the market
        }
      }
    }
  }

  printf("Woman  Man\n");
  for (int i = 0; i < N; i++) {
    printf(" %d\t%d\n", i, wPartner[i]);
  }
}

int main() {
  // Rows 0-3: men's preference lists (row m = man m's ranked women).
  // Rows 4-7: women's preference lists (row N+w = woman w's ranked men).
  int prefer[2 * N][N] = {
    {0, 1, 2, 3},
    {0, 2, 3, 1},
    {1, 0, 3, 2},
    {0, 3, 1, 2},
    {0, 1, 2, 3},
    {0, 2, 3, 1},
    {1, 0, 3, 2},
    {0, 3, 1, 2}
  };

  stableMarriage(prefer);

  return 0;
}
