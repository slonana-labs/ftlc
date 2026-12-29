// A private constant in the template arguments of a member's return type.
#include <array>
#include <cstdio>
class C { static constexpr int K = 2; std::array<int, K> g(); public: int h() { return g()[0]; } };
std::array<int, C::K> C::g() { return {7}; }
int main() { C c; printf("%d\n", c.h()); }
