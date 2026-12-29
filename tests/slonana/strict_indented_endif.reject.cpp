// An indented #endif closes its block: the name after it is checked again.
// flags=-fstrict-std
#include <cstdio>
#if 1
  #endif
uint8_t x;
int main() { return x; }
