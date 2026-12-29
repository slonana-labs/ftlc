// flags=-fstrict-std
// partial_sort/stable_sort without a comparator, and sort/nth_element through a proxy iterator.
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <vector>
struct Ref {
  int* p;
  operator int() const { return *p; }
  Ref& operator=(int v) { *p = v; return *this; }
  Ref& operator=(const Ref& o) { *p = *o.p; return *this; }
  friend void swap(Ref a, Ref b) { int t = *a.p; *a.p = *b.p; *b.p = t; }
};
struct It {
  using iterator_category = std::random_access_iterator_tag;
  using value_type = int;
  using difference_type = long;
  using reference = Ref;
  using pointer = int*;
  int* p;
  Ref operator*() const { return {p}; }
  Ref operator[](long n) const { return {p + n}; }
  It& operator++() { ++p; return *this; }
  It& operator--() { --p; return *this; }
  It operator++(int) { It o = *this; ++p; return o; }
  It operator--(int) { It o = *this; --p; return o; }
  It& operator+=(long n) { p += n; return *this; }
  It& operator-=(long n) { p -= n; return *this; }
  friend It operator+(It a, long n) { return {a.p + n}; }
  friend It operator+(long n, It a) { return {a.p + n}; }
  friend It operator-(It a, long n) { return {a.p - n}; }
  friend long operator-(It a, It b) { return a.p - b.p; }
  friend bool operator==(It a, It b) { return a.p == b.p; }
  friend auto operator<=>(It a, It b) { return a.p <=> b.p; }
};
static void show(const int* a, int n) { for (int i = 0; i < n; ++i) printf("%d ", a[i]); printf("\n"); }
static void fill(int* a, int n) { for (int i = 0; i < n; ++i) a[i] = (i * 37 + 11) % 101; }
int main() {
  int a[60];
  fill(a, 60); std::partial_sort(a, a + 5, a + 60); show(a, 5);
  fill(a, 60); std::stable_sort(a, a + 60); show(a, 60);
  std::vector<int> v(60);
  fill(v.data(), 60); std::partial_sort(v.begin(), v.begin() + 5, v.end()); show(v.data(), 5);
  fill(v.data(), 60); std::stable_sort(v.begin(), v.end()); show(v.data(), 60);
  fill(a, 60); std::sort(It{a}, It{a + 60}); show(a, 60);
  fill(a, 60); std::nth_element(It{a}, It{a + 20}, It{a + 60}); printf("%d\n", a[20]);
  fill(a, 12); std::sort(It{a}, It{a + 12}); show(a, 12);
}
