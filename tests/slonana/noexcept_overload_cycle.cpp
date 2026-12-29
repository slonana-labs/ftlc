#include <utility>
#include <cstdio>
namespace m {
template <int N> struct B { long v = N; };
template <int N> void mul(B<N>& r, const B<N>& a, const unsigned& v) noexcept { r.v = a.v * v; }
template <int N> void mul(B<N>& r, const B<N>& a, const long& v) noexcept(noexcept(mul(std::declval<B<N>&>(), std::declval<const B<N>&>(), std::declval<const unsigned&>()))) { mul(r, a, (unsigned)v); }
}
int main() { m::B<3> b; mul(b, b, 5u); printf("%ld %d\n", b.v, (int)noexcept(mul(b, b, 5u))); }
