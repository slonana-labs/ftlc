// A global typed @object inside .text is data that C can name.
#include <stdio.h>
extern const unsigned table[4];
unsigned sum(void);
int main(void) { printf("%u %u %u %d\n", table[0] + table[3], sum(), table[2], (int)((unsigned long)table % 64)); return 0; }
