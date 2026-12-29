// Another thread frees a large backlog; the allocating thread's next mallocs must not pay for all of it at once.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <utility>
#include <vector>
int main() {
  std::vector<char*> v(600000);
  for (char*& p : v) p = new char[48], std::memset(p, 1, 48);
  // a scattered order, as a tree or hash table frees its nodes
  for (size_t i = v.size() - 1, r = 12345; i > 0; --i) r = r * 6364136223846793005u + 1442695040888963407u, std::swap(v[i], v[(r >> 16) % (i + 1)]);
  std::thread([&] { for (char* p : v) delete[] p; }).join();
  double worst = 0;
  for (int i = 0; i < 20000; ++i) {
    auto a = std::chrono::steady_clock::now();
    char* p = new char[48]; p[0] = char(i);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count();
    if (ms > worst) worst = ms;
  }
  if (worst < 20.0) std::puts("no stall"); else std::printf("stall %.1f ms\n", worst);
}
