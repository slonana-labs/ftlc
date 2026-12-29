// flags=-fstrict-std
// Names this file declares itself, or only mentions in disabled code, need no #include.
#include <cstdio>
using uint8_t = unsigned char;
#define uint32_t unsigned
#if 0
uint16_t never_compiled;
#endif
int main() {
  uint8_t x = 3;
  uint32_t y = 4;
  printf("%d %u\n", x, y);
}
