.comm cap,4
.text
.globl peek_asm
peek_asm:
  movl cap(%rip), %eax
  ret
.section .note.GNU-stack,"",@progbits
