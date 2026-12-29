// flags=-fstrict-std
// Iteration order after max_load_factor, copy, move, merge and reserve.
#include <cstdio>
#include <unordered_map>
#include <unordered_set>
template <class C> static void show(const C& c) { for (auto& x : c) printf("%d ", (int)x); printf("\n"); }
int main() {
  for (float f : {0.25f, 0.7f, 1.0f, 2.0f, 4.0f}) {
    std::unordered_set<int> s;
    s.max_load_factor(f);
    for (int i = 0; i < 70; ++i) s.insert(i * 7);
    show(s);
    std::unordered_set<int> copy = s, moved = std::move(copy), assigned;
    assigned = s;
    for (int i = 100; i < 130; ++i) moved.insert(i), assigned.insert(i);
    show(moved), show(assigned);
    std::unordered_set<int> r;
    for (int i = 0; i < 20; ++i) r.insert(i);
    r.max_load_factor(f);
    show(r);
    r.insert(500), show(r);
    r.reserve(90), show(r);
  }
  for (float f : {0.25f, 4.0f}) {
    std::unordered_set<int> from;
    from.max_load_factor(f);
    for (int i = 0; i < 20; ++i) from.insert(i);
    std::unordered_set<int> to = std::move(from);
    for (int i = 0; i < 40; ++i) from.insert(i * 3);
    show(from), show(to);
  }
  std::unordered_set<int> e;
  e.max_load_factor(0.05f);
  e.rehash(11);
  e.insert(47), e.insert(30), e.insert(275), show(e);
  std::unordered_set<int> a{1, 2}, b;
  for (int i = 10; i < 40; ++i) b.insert(i);
  a.merge(b), show(a), show(b);
  std::unordered_set<int> c{10, 11, 12}, d;
  for (int i = 0; i < 40; ++i) d.insert(i);
  c.merge(d), show(c), show(d);
  std::unordered_multiset<int> m{1, 2}, n;
  for (int i = 0; i < 30; ++i) n.insert(i % 11);
  m.merge(n), show(m);
}
