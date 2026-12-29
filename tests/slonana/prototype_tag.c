// A tag first named in a prototype in another file must not become this file's struct S (OpenSSL stack_st_X509).
#include <stdio.h>
typedef struct S *(*fn)(void);
struct X { struct S *(*f)(void); };
int first(void);
fn get(void *p) { struct X *x = p; return x->f; }
static struct S *mine(void) { return 0; }
int main(void) { struct X x; x.f = mine; printf("%d %d\n", get(&x) == mine, first()); return 0; }
