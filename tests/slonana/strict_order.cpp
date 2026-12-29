// flags=-fstrict-std
// GCC order: rand, std::hash, unordered iteration, equal elements after sort and heap functions, shuffle.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <random>
int main() {
  srand(7); printf("rand:"); for (int i = 0; i < 6; ++i) printf(" %d", rand()); printf("\n");
  printf("hash: %zu %zu %zu %zu\n", std::hash<std::string>{}("slonana"), std::hash<int>{}(42), std::hash<double>{}(1.5), std::hash<std::string>{}(""));
  std::unordered_map<int, int> m; for (int i = 0; i < 40; ++i) m[i * 7919 % 101] = i; printf("umap:"); for (auto& [k, v] : m) printf(" %d", k); printf("\n");
  std::unordered_set<std::string> s; for (int i = 0; i < 30; ++i) s.insert("k" + std::to_string(i)); s.erase("k3"); printf("uset:"); for (auto& k : s) printf(" %s", k.c_str()); printf("\n");
  std::unordered_multimap<int, int> mm; for (int i = 0; i < 20; ++i) mm.emplace(i % 5, i); printf("multi:"); for (auto& [k, v] : mm) printf(" %d:%d", k, v); printf("\n");
  struct E { int key, id; }; std::vector<E> e; std::mt19937 g(1); for (int i = 0; i < 200; ++i) e.push_back({int(g() % 8), i});
  auto by = [](const E& a, const E& b) { return a.key < b.key; };
  auto x = e; std::sort(x.begin(), x.end(), by); printf("sort:"); for (int i = 0; i < 40; ++i) printf(" %d", x[i].id); printf("\n");
  auto y = e; std::nth_element(y.begin(), y.begin() + 50, y.end(), by); printf("nth: %d %d %d\n", y[0].id, y[50].id, y[199].id);
  auto z = e; std::partial_sort(z.begin(), z.begin() + 10, z.end(), by); printf("psort:"); for (int i = 0; i < 12; ++i) printf(" %d", z[i].id); printf("\n");
  auto h = e; std::make_heap(h.begin(), h.end(), by); std::pop_heap(h.begin(), h.end(), by); printf("heap: %d %d %d\n", h[0].id, h[1].id, h[199].id);
  std::shuffle(x.begin(), x.end(), std::mt19937(3)); std::uniform_int_distribution<int> d(0, 1000); std::mt19937 g2(5); printf("shuffle: %d %d dist: %d %d\n", x[0].id, x[1].id, d(g2), d(g2));
}
