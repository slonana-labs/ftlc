// std=c++17
// A constructor written with its template-id in a full specialization (simdjson does this).
#include <cstdio>
template <class T> struct B { B(); int v; };
template <> struct B<int> { B<int>() : v(3) {} int v; };
int main() { B<int> b; printf("%d\n", b.v); }
