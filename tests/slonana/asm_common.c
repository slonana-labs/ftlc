// A .comm symbol in assembly and a definition in C name one object (blst __blst_platform_cap).
#include <stdio.h>
int cap = 0;
extern int peek_asm(void);
int main(void) { cap = 7; printf("%d\n", peek_asm()); return 0; }
