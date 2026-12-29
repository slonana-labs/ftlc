// flags=-fstrict-std
// 20000 draws each of std::shuffle, std::sample and the distributions that match GCC (poisson, binomial, negative
// binomial differ; cauchy differs through tan).
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <numeric>
#include <random>
#include <vector>
#include <list>
#define D(name, gen, expr) { gen g(12); unsigned long long h = 14695981039346656037ull; for (int i = 0; i < 20000; ++i) { double d = double(expr); unsigned long long b; std::memcpy(&b, &d, 8); h = (h ^ b) * 1099511628211ull; } printf("%s %llx\n", name, h); }
int main() {
  std::uniform_int_distribution<int> ui(-7, 1000); std::uniform_int_distribution<long long> ul(0, 1LL << 40);
  std::uniform_real_distribution<double> ur(1, 5); std::uniform_real_distribution<float> uf(0, 1);
  std::normal_distribution<double> no(3, 2); std::exponential_distribution<double> ex(1.5); std::bernoulli_distribution be(0.3);
  std::poisson_distribution<int> po(4), po2(40); std::binomial_distribution<int> bi(20, 0.4), bi2(200, 0.3); std::geometric_distribution<int> ge(0.2);
  std::gamma_distribution<double> ga(2.5, 1.2); std::discrete_distribution<int> di{1, 5, 2, 9}; std::lognormal_distribution<double> ln; std::chi_squared_distribution<double> ch(3);
  std::cauchy_distribution<double> ca; std::weibull_distribution<double> we(2, 3); std::student_t_distribution<double> st(5); std::fisher_f_distribution<double> fi(4, 6);
  std::extreme_value_distribution<double> ev; std::negative_binomial_distribution<int> nb(5, .5);
  D("uint", std::mt19937, ui(g)) D("uint64", std::mt19937_64, ul(g)) D("uint_minstd", std::minstd_rand, ui(g)) D("ureal", std::mt19937, ur(g)) D("ufloat", std::mt19937, uf(g))
  D("normal", std::mt19937, no(g)) D("expo", std::mt19937, ex(g)) D("bern", std::mt19937, be(g))
  D("geom", std::mt19937, ge(g)) D("gamma", std::mt19937, ga(g)) D("discrete", std::mt19937, di(g)) D("gamma_small", std::mt19937, std::gamma_distribution<double>(0.4, 2)(g))
  D("lognorm", std::mt19937, ln(g)) D("chi", std::mt19937, ch(g)) D("weibull", std::mt19937, we(g)) D("student", std::mt19937, st(g)) D("fisher", std::mt19937, fi(g))
  D("extreme", std::mt19937, ev(g))
  for (int n : {10, 11, 70000}) { std::vector<int> v(n); std::iota(v.begin(), v.end(), 0); std::shuffle(v.begin(), v.end(), std::mt19937(4)); printf("shuffle%d %d %d %d %d\n", n, v[0], v[1], v[2], v[n-1]); }
  std::vector<int> src(100), out(7); std::iota(src.begin(), src.end(), 0); std::list<int> l(src.begin(), src.end());
  std::sample(src.begin(), src.end(), out.begin(), 7, std::mt19937(9)); printf("sample_ra"); for (int x : out) printf(" %d", x); printf("\n");
  std::vector<int> o2; std::sample(l.begin(), l.end(), std::back_inserter(o2), 7, std::mt19937(9)); printf("sample_fw"); for (int x : o2) printf(" %d", x); printf("\n");
}
