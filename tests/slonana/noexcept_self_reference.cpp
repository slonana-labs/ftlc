#include <utility>
#include <cstdio>
namespace m {
template <int N> struct B { int v = N; };
template <int N> void mul(B<N>& r, const B<N>& a, long v) noexcept { r.v = a.v * (int)v; }
template <int N> void mul(B<N>& r, long v) noexcept(noexcept(mul(std::declval<B<N>&>(), std::declval<const B<N>&>(), std::declval<const long&>()))) { mul(r, r, v); }
}
int main() { m::B<3> b; mul(b, 5L); printf("%d %d\n", b.v, (int)noexcept(mul(b, 5L))); }
