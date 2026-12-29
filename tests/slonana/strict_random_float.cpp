// flags=-fstrict-std
// float distributions draw from the engine and compute as libstdc++ does.
#include <cstdio>
#include <cstring>
#include <random>
template <class D> static void show(D d) {
  std::mt19937 g(1);
  unsigned long h = 0;
  for (int i = 0; i < 100000; ++i) {
    auto v = d(g);
    unsigned long bits = 0;
    memcpy(&bits, &v, sizeof v);
    h = h * 1099511628211UL ^ bits;
  }
  printf("%lx ", h);
  printf("%u\n", (unsigned)g());
}
int main() {
  show(std::exponential_distribution<float>(1.5f));
  show(std::weibull_distribution<float>(2, 3));
  show(std::extreme_value_distribution<float>(1, 2));
  // not cauchy: our tanf differs from glibc's in the last bit (docs/differences.md)
  for (float a : {0.5f, 1.0f, 2.0f, 7.5f}) show(std::gamma_distribution<float>(a, 2));
  show(std::chi_squared_distribution<float>(3));
  show(std::student_t_distribution<float>(5));
  show(std::fisher_f_distribution<float>(4, 6));
  show(std::normal_distribution<float>(1, 2));
  show(std::lognormal_distribution<float>(0, 1));
  show(std::exponential_distribution<float>(0.3f));
  show(std::weibull_distribution<float>(0.3f, 2));
  show(std::gamma_distribution<float>(0.3f, 1.7f));
  show(std::exponential_distribution<double>(1.5));
  show(std::gamma_distribution<double>(0.5, 2));
}
