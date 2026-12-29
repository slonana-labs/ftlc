// A class template derived from std::array with its own operator== must not hide the array comparisons.
#include <array>
#include <vector>
#include <optional>
#include <map>
#include <set>
#include <algorithm>
#include <cstdio>
#include <cstdint>
template <unsigned long N> struct FB : std::array<uint8_t, N> {
  bool operator==(const std::vector<uint8_t> &v) const { return v.size() == N; }
};
using K = FB<32>;
constexpr bool ce() { std::array<int,3> a{1,2,3}, b{1,2,4}; return a != b && a < b && b > a && a <= a && (a <=> b) < 0; }
static_assert(ce());
int main() {
  K a{}, b{}; b[31] = 1;
  std::vector<uint8_t> v(32);
  std::optional<K> o = a, p = b;
  std::map<K, int> m; m[a] = 1; m[b] = 2; std::set<std::pair<K,int>> s{{a,1},{b,1},{a,1}};
  std::vector<K> vk{b, a}; std::sort(vk.begin(), vk.end());
  std::array<int,100> x{}, y{}; y[99] = -1; std::array<double,2> d{1,2}, e{1,2};
  printf("%d%d%d%d%d %d%d%d %zu %zu %d %d%d%d%d\n", a == b, a != b, a < b, a == v, a != v,
         o == p, o != p, *o == a, m.size(), s.size(), (int)(std::find(vk.begin(), vk.end(), b) - vk.begin()),
         x == y, y < x, (x <=> y) > 0, d == e);
}
