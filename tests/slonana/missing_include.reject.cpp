// flags=-fstrict-std
// GCC rejects this: std::vector with no header that provides it.
#include <cstdio>
int main() {
  std::vector<int> v{1};
  printf("%zu\n", v.size());
}
