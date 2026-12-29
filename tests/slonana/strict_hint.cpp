// flags=-fstrict-std
// Hinted multimap inserts across rehashes: the hint's neighbour must be read after the table has grown.
#include <cstdio>
#include <string>
#include <unordered_map>
#include <unordered_set>
int main() {
  std::unordered_multimap<int, int> m; std::unordered_multiset<std::string> s;
  for (int i = 0; i < 3000; ++i) {
    int k = i * 7 % 41 + (i % 5 ? 0 : i);
    auto it = m.find(k); if (it != m.end() && i % 3) m.emplace_hint(it, k, i); else m.insert({k, i});
    auto t = s.find("k" + std::to_string(k)); if (t != s.end() && i % 2) s.insert(t, *t); else s.insert("k" + std::to_string(k));
    if (i % 250 == 0) { for (auto& [a, b] : m) printf("%d:%d ", a, b); for (auto& x : s) printf("%s ", x.c_str()); printf("\n"); }
  }
}
