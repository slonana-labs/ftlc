.comm cap,4
.comm other,4
.text
.globl peek_asm
peek_asm:
  movl $5, other(%rip)
  movl cap(%rip), %eax
  imull $10, %eax
  addl other(%rip), %eax
  ret
.section .note.GNU-stack,"",@progbits
