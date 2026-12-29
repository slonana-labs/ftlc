// Assembly hands C function addresses (OpenSSL poly1305_init); calling them must reach that code, not return 0.
#include <stdio.h>
typedef int (*f_t)(void*, int);
struct fs { f_t blocks, emit; };
int ainit(struct fs *);
int main(void) { struct fs s = {0, 0}; int r = ainit(&s); printf("%d ", r); printf("%d %d\n", s.blocks(0, 1), s.emit(0, 2)); return 0; }
