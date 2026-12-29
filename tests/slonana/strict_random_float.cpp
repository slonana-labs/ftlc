// flags=-fstrict-std
// float distributions draw from the engine and compute as libstdc++ does.
#include <cstdio>
#include <random>
template <class D> static void show(D d) {
  std::mt19937 g(1);
  for (int i = 0; i < 12; ++i) printf("%.4g ", d(g));
  printf("%u\n", (unsigned)g());
}
int main() {
  show(std::exponential_distribution<float>(1.5f));
  show(std::weibull_distribution<float>(2, 3));
  show(std::extreme_value_distribution<float>(1, 2));
  show(std::cauchy_distribution<float>(0, 1));
  for (float a : {0.5f, 1.0f, 2.0f, 7.5f}) show(std::gamma_distribution<float>(a, 2));
  show(std::chi_squared_distribution<float>(3));
  show(std::student_t_distribution<float>(5));
  show(std::fisher_f_distribution<float>(4, 6));
  show(std::exponential_distribution<double>(1.5));
  show(std::gamma_distribution<double>(0.5, 2));
}
