// An include guard is not a condition: names inside it are checked.
// flags=-fstrict-std
#include <cstdio>
#ifndef GUARD_H
#define GUARD_H
#if 0
#define uint8_t int
#endif
uint8_t x;
#endif
int main() { return x; }
