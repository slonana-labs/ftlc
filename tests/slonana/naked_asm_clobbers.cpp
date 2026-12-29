#include <cstdio>
extern "C" __attribute__((naked)) long add2(long, long) { asm volatile("movq %%rdi, %%rax\n\taddq %%rsi, %%rax\n\tret\n\t" ::: "memory"); }
extern "C" __attribute__((naked)) long sub2(long, long) { asm("movq %rdi, %rax\n\tsubq %rsi, %rax\n\tret\n\t"); }
int main() { printf("%ld %ld\n", add2(40, 2), sub2(44, 2)); }
