// noexcept of a recursive template whose parameter types stay the same at every level.
#include <cstdio>
struct Leaf { static constexpr bool leaf = true; };
template <class T> struct Node { static constexpr bool leaf = false; using inner = T; };
struct A {};
template <class T> requires(T::leaf) void f(A) noexcept {}
template <class T> requires(!T::leaf) void f(A a) noexcept(noexcept(f<typename T::inner>(a))) {}
int main() {
  printf("%d\n", (int)noexcept(f<Node<Node<Leaf>>>(A{})));
  printf("%d\n", (int)noexcept(f<Node<Leaf>>(A{})));
  printf("%d\n", (int)noexcept(f<Leaf>(A{})));
}
