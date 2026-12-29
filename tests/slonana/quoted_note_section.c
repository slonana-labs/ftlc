// A .section name written in quotes is still a note section, so its label differences are not code or data.
#include <stdio.h>
int answer(void);
__asm__(".text\n.globl answer\nanswer:\n  movl $42, %eax\n  ret\n"
        ".section \".note.gnu.property\", \"a\"\n.p2align 3\n.long 1f - 0f\n.long 4f - 1f\n.long 5\n0:\n.byte 0x47\n.byte 0x4e\n.byte 0x55\n.byte 0\n"
        "1:\n.p2align 3\n.long 0xc0000002\n.long 3f - 2f\n2:\n.long 3\n3:\n.p2align 3\n4:\n.text\n");
int main(void) { printf("%d\n", answer()); return 0; }
