.text
.globl pinit
.type pinit,@function
pinit:
  movl $7, %eax
  ret
.section .note.GNU-stack,"",@progbits
