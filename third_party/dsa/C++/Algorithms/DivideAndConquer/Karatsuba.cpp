// Karatsuba multiplication - beats the schoolbook O(n^2) digit-by-digit
// multiply by splitting each number into a high and low half and doing
// only 3 recursive multiplications instead of 4 (the classic trick:
// z1 can be derived from z0, z2 and one extra product). O(n^1.585).
#include <iostream>
#include <cmath>
using namespace std;

int numDigits(long long n) {
  int count = 0;
  if (n == 0) {
    return 1;
  }
  while (n > 0) {
    count++;
    n /= 10;
  }
  return count;
}

long long karatsuba(long long x, long long y) {
  // base case: single-digit multiply, just do it directly
  if (x < 10 || y < 10) {
    return x * y;
  }

  int n = max(numDigits(x), numDigits(y));
  int half = n / 2;
  long long power = (long long)pow(10, half);

  // split each number as high*power + low
  long long high1 = x / power, low1 = x % power;
  long long high2 = y / power, low2 = y % power;

  // z0 = low1*low2, z2 = high1*high2 - these two plus one more
  // multiplication (on the sums) are enough to reconstruct the full
  // product without a 4th recursive call
  long long z0 = karatsuba(low1, low2);
  long long z1 = karatsuba(low1 + high1, low2 + high2);
  long long z2 = karatsuba(high1, high2);

  // x*y = z2*10^(2*half) + (z1 - z2 - z0)*10^half + z0
  return z2 * (long long)pow(10, 2 * half) + (z1 - z2 - z0) * power + z0;
}

int main() {
  long long x = 1234;
  long long y = 5678;

  cout << "Product: " << karatsuba(x, y) << endl;

  return 0;
}
