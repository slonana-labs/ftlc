// A static function in one file and a global assembly label of the same name are separate symbols (OpenSSL poly1305_init).
#include <stdio.h>
static int pinit(int x) { return x + 1; }
int other(void);
int main(void) { printf("%d %d\n", pinit(1), other()); return 0; }
