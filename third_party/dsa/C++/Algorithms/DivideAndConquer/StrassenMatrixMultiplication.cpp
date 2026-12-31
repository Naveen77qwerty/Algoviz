// Strassen's algorithm for matrix multiplication.
// Naive multiplication of two n x n matrices splits into 8 recursive
// multiplications of the n/2 submatrices; Strassen found a way to do it
// with just 7 (at the cost of extra additions), which drops the
// complexity from O(n^3) to about O(n^2.807). Only worth it for large n
// since the constant factor and recursion overhead are higher.
#include <iostream>
#include <vector>
using namespace std;

typedef vector<vector<int>> Matrix;

// adds (sign=1) or subtracts (sign=-1) two matrices - reused everywhere
// below instead of writing separate add/subtract functions
Matrix addMatrix(Matrix &a, Matrix &b, int sign) {
  int n = a.size();
  Matrix result(n, vector<int>(n));

  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      result[i][j] = a[i][j] + sign * b[i][j];
    }
  }

  return result;
}

Matrix strassen(Matrix &a, Matrix &b) {
  int n = a.size();
  if (n == 0)
    return {};
  if ((n & (n - 1)) != 0) {
    int size = 1;
    while (size < n)
      size *= 2;
    Matrix pa(size, vector<int>(size)), pb(size, vector<int>(size));
    for (int i = 0; i < n; i++)
      for (int j = 0; j < n; j++) {
        pa[i][j] = a[i][j];
        pb[i][j] = b[i][j];
      }
    Matrix product = strassen(pa, pb);
    Matrix result(n, vector<int>(n));
    for (int i = 0; i < n; i++)
      for (int j = 0; j < n; j++)
        result[i][j] = product[i][j];
    return result;
  }
  Matrix result(n, vector<int>(n));

  // 1x1 "matrix" multiply is just a scalar multiply - base case
  if (n == 1) {
    result[0][0] = a[0][0] * b[0][0];
    return result;
  }

  // carve each matrix into four n/2 x n/2 quadrants
  int half = n / 2;
  Matrix a11(half, vector<int>(half)), a12(half, vector<int>(half));
  Matrix a21(half, vector<int>(half)), a22(half, vector<int>(half));
  Matrix b11(half, vector<int>(half)), b12(half, vector<int>(half));
  Matrix b21(half, vector<int>(half)), b22(half, vector<int>(half));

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

  // the 7 magic products - this is the whole trick, standard block
  // multiplication would need 8 of these (one per quadrant pairing)
  Matrix t1 = addMatrix(a11, a22, 1);
  Matrix t2 = addMatrix(b11, b22, 1);
  Matrix m1 = strassen(t1, t2);

  Matrix t3 = addMatrix(a21, a22, 1);
  Matrix m2 = strassen(t3, b11);

  Matrix t4 = addMatrix(b12, b22, -1);
  Matrix m3 = strassen(a11, t4);

  Matrix t5 = addMatrix(b21, b11, -1);
  Matrix m4 = strassen(a22, t5);

  Matrix t6 = addMatrix(a11, a12, 1);
  Matrix m5 = strassen(t6, b22);

  Matrix t7 = addMatrix(a21, a11, -1);
  Matrix t8 = addMatrix(b11, b12, 1);
  Matrix m6 = strassen(t7, t8);

  Matrix t9 = addMatrix(a12, a22, -1);
  Matrix t10 = addMatrix(b21, b22, 1);
  Matrix m7 = strassen(t9, t10);

  // combine the 7 products back into the 4 result quadrants
  for (int i = 0; i < half; i++) {
    for (int j = 0; j < half; j++) {
      result[i][j] = m1[i][j] + m4[i][j] - m5[i][j] + m7[i][j];
      result[i][j + half] = m3[i][j] + m5[i][j];
      result[i + half][j] = m2[i][j] + m4[i][j];
      result[i + half][j + half] = m1[i][j] - m2[i][j] + m3[i][j] + m6[i][j];
    }
  }

  return result;
}

void printMatrix(Matrix &m) {
  for (auto &row : m) {
    for (int val : row) {
      cout << val << " ";
    }
    cout << endl;
  }
}

int main() {
  Matrix a = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}, {13, 14, 15, 16}};
  Matrix b = {{16, 15, 14, 13}, {12, 11, 10, 9}, {8, 7, 6, 5}, {4, 3, 2, 1}};

  Matrix result = strassen(a, b);
  printMatrix(result);

  return 0;
}
