typedef struct { int X, Y, Z; } point_t;
const point_t G = { 1, 2, 3 };
#include <stdio.h>
int peek(void);
int main(void) { printf("%d %d %d\n", G.Z, peek(), (int)sizeof G); return 0; }
