// flags=-fstrict-std
// GCC iteration order of unordered containers under random insert, erase, rehash, copy, swap and merge.
#include <cstdio>
#include <string>
#include <random>
#include <unordered_map>
#include <unordered_set>
template <class C> void dump(const char* n, const C& c) { unsigned long long h = 1469598103934665603ull; for (auto& x : c) { if constexpr (requires { x.first; }) h = (h ^ (std::hash<std::decay_t<decltype(x.first)>>{}(x.first) * 31 + x.second)) * 1099511628211ull; else h = (h ^ std::hash<std::decay_t<decltype(x)>>{}(x)) * 1099511628211ull; } printf("%s %zu %llx\n", n, c.size(), h); }
int main() {
  std::mt19937 g(5);
  std::unordered_map<int, int> m; std::unordered_set<std::string> s; std::unordered_multimap<int, int> mm; std::unordered_multiset<std::string> ms;
  for (int op = 0; op < 200000; ++op) {
    int r = g() % 100, k = g() % (op < 100000 ? 500 : 20000);
    auto str = "key-" + std::to_string(k);
    if (r < 45) { m[k] = op; s.insert(str); mm.emplace(k % 700, op); ms.insert("m" + std::to_string(k % 90)); }
    else if (r < 70) { m.erase(k); s.erase(str); if (auto it = mm.find(k % 700); it != mm.end()) mm.erase(it); }
    else if (r < 72) { mm.erase(k % 700); ms.erase("m" + std::to_string(k % 90)); }
    else if (r < 80) { m.try_emplace(k, -op); s.emplace(str); }
    else if (g() % 2000 == 0) { if (r < 85) m.clear(), s.clear(); else if (r < 88) m.rehash(k), mm.reserve(k); else if (r < 91) { auto c = m; m = c; auto d = mm; mm = std::move(d); } else if (r < 94) { std::unordered_set<std::string> t = s; t.insert("zz"); s.swap(t); } else if (r < 97) { auto node = m.extract(m.begin()); if (node) { node.key() += 100000; m.insert(std::move(node)); } } else { std::unordered_set<std::string> u{"a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p"}; s.merge(u); } }
    if (op % 997 == 0) { dump("m", m); dump("s", s); dump("mm", mm); dump("ms", ms); }
  }
}
