// Strassen's algorithm for matrix multiplication.
// Naive multiplication of two NxN matrices needs 8 recursive submatrix
// products; Strassen gets away with just 7 (m1..m7 below), trading a
// handful of extra additions for one fewer multiplication branch. That
// changes the complexity from O(n^3) to about O(n^2.807).
// Other sizes are padded with zeros to a power of 2 before splitting.
#include <stdio.h>
#include <stdlib.h>

int **allocMatrix(int n) {
  int **m = malloc(n * sizeof(int *));
  for (int i = 0; i < n; i++) {
    m[i] = malloc(n * sizeof(int));
  }
  return m;
}

void freeMatrix(int **m, int n) {
  for (int i = 0; i < n; i++) {
    free(m[i]);
  }
  free(m);
}

// sign = 1 for addition, -1 for subtraction - saves writing a separate subMatrix
int **addMatrix(int **a, int **b, int n, int sign) {
  int **result = allocMatrix(n);
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      result[i][j] = a[i][j] + sign * b[i][j];
    }
  }
  return result;
}

int **strassen(int **a, int **b, int n) {
  if (n <= 0)
    return NULL;
  if ((n & (n - 1)) != 0) {
    int size = 1;
    while (size < n)
      size *= 2;
    int **pa = allocMatrix(size), **pb = allocMatrix(size);
    for (int i = 0; i < size; i++)
      for (int j = 0; j < size; j++) {
        pa[i][j] = i < n && j < n ? a[i][j] : 0;
        pb[i][j] = i < n && j < n ? b[i][j] : 0;
      }
    int **product = strassen(pa, pb, size);
    int **result = allocMatrix(n);
    for (int i = 0; i < n; i++)
      for (int j = 0; j < n; j++)
        result[i][j] = product[i][j];
    freeMatrix(pa, size);
    freeMatrix(pb, size);
    freeMatrix(product, size);
    return result;
  }
  int **result = allocMatrix(n);

  // 1x1 "matrix" multiply is just plain multiplication - base case
  if (n == 1) {
    result[0][0] = a[0][0] * b[0][0];
    return result;
  }

  // split both matrices into four quadrants each
  int half = n / 2;
  int **a11 = allocMatrix(half), **a12 = allocMatrix(half);
  int **a21 = allocMatrix(half), **a22 = allocMatrix(half);
  int **b11 = allocMatrix(half), **b12 = allocMatrix(half);
  int **b21 = allocMatrix(half), **b22 = allocMatrix(half);

  for (int i = 0; i < half; i++) {
    for (int j = 0; j < half; j++) {
      a11[i][j] = a[i][j];
      a12[i][j] = a[i][j + half];
      a21[i][j] = a[i + half][j];
      a22[i][j] = a[i + half][j + half];

      b11[i][j] = b[i][j];
      b12[i][j] = b[i][j + half];
      b21[i][j] = b[i + half][j];
      b22[i][j] = b[i + half][j + half];
    }
  }

  // the 7 magic products - this specific combination of sums/differences
  // is what lets the final quadrants be reconstructed with only 7
  // recursive calls instead of the 8 a naive block multiply would need
  int **t1 = addMatrix(a11, a22, half, 1);
  int **t2 = addMatrix(b11, b22, half, 1);
  int **m1 = strassen(t1, t2, half);

  int **t3 = addMatrix(a21, a22, half, 1);
  int **m2 = strassen(t3, b11, half);

  int **t4 = addMatrix(b12, b22, half, -1);
  int **m3 = strassen(a11, t4, half);

  int **t5 = addMatrix(b21, b11, half, -1);
  int **m4 = strassen(a22, t5, half);

  int **t6 = addMatrix(a11, a12, half, 1);
  int **m5 = strassen(t6, b22, half);

  int **t7 = addMatrix(a21, a11, half, -1);
  int **t8 = addMatrix(b11, b12, half, 1);
  int **m6 = strassen(t7, t8, half);

  int **t9 = addMatrix(a12, a22, half, -1);
  int **t10 = addMatrix(b21, b22, half, 1);
  int **m7 = strassen(t9, t10, half);

  // combine the 7 products back into the 4 result quadrants
  for (int i = 0; i < half; i++) {
    for (int j = 0; j < half; j++) {
      result[i][j] = m1[i][j] + m4[i][j] - m5[i][j] + m7[i][j];
      result[i][j + half] = m3[i][j] + m5[i][j];
      result[i + half][j] = m2[i][j] + m4[i][j];
      result[i + half][j + half] = m1[i][j] - m2[i][j] + m3[i][j] + m6[i][j];
    }
  }

  // clean up every temp matrix we allocated along the way
  int **temps[] = {a11, a12, a21, a22, b11, b12, b21, b22,
                    t1, t2, t3, t4, t5, t6, t7, t8, t9, t10,
                    m1, m2, m3, m4, m5, m6, m7};
  for (int i = 0; i < 25; i++) {
    freeMatrix(temps[i], half);
  }

  return result;
}

void printMatrix(int **m, int n) {
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      printf("%d ", m[i][j]);
    }
    printf("\n");
  }
}

int main() {
  int n = 4;
  int **a = allocMatrix(n);
  int **b = allocMatrix(n);

  int valuesA[4][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}};
  int valuesB[4][4] = {{16, 15, 14, 13}, {12, 11, 10, 9}, {8, 7, 6, 5}, {4, 3, 2, 1}};

  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      a[i][j] = valuesA[i][j];
      b[i][j] = valuesB[i][j];
    }
  }

  int **result = strassen(a, b, n);
  printMatrix(result, n);

  freeMatrix(a, n);
  freeMatrix(b, n);
  freeMatrix(result, n);

  return 0;
}
