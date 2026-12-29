// A member declared through decltype may still name its class's private members.
#include <cstdio>
template <class T> struct A { T v; };
class C {
  using K = int;
  static A<K> y;
public:
  static int sum() { return y.v; }
};
decltype(A<C::K>{}) C::y{4};
int main() { printf("%d\n", C::sum()); }
