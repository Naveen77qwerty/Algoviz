// Karatsuba multiplication - multiplies two big numbers using 3
// recursive multiplications instead of the schoolbook 4, which drops
// the complexity from O(n^2) to roughly O(n^1.585).
// Trick: split each number into a high and low half, then note that
// the middle cross-term (high1*low2 + low1*high2) can be recovered from
// a single product of the sums, (low1+high1)*(low2+high2), minus the two
// products you already computed for the other terms.
#include <stdio.h>
#include <math.h>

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
  // small enough to just multiply directly - base case
  if (x < 10 || y < 10) {
    return x * y;
  }

  // split point: half the digits of whichever number is longer
  int n = numDigits(x) > numDigits(y) ? numDigits(x) : numDigits(y);
  int half = n / 2;
  long long power = (long long)pow(10, half);

  long long high1 = x / power, low1 = x % power;
  long long high2 = y / power, low2 = y % power;

  // z0 = low*low, z2 = high*high, z1 = (low+high)*(low+high) which
  // hides the cross term we need - only 3 recursive calls total
  long long z0 = karatsuba(low1, low2);
  long long z1 = karatsuba(low1 + high1, low2 + high2);
  long long z2 = karatsuba(high1, high2);

  // reassemble: high*high shifted by 2*half digits, plus the cross
  // term (z1 - z2 - z0) shifted by half digits, plus low*low
  return z2 * (long long)pow(10, 2 * half) + (z1 - z2 - z0) * power + z0;
}

int main() {
  long long x = 1234;
  long long y = 5678;

  printf("Product: %lld\n", karatsuba(x, y));

  return 0;
}
