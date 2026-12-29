.text
.globl ainit
.type ainit,@function
ainit:
  leaq ablk(%rip), %rax
  movq %rax, 0(%rdi)
  leaq aemit(%rip), %rax
  movq %rax, 8(%rdi)
  movl $1, %eax
  ret
.type ablk,@function
.align 32
ablk:
  movl %esi, %eax
  addl $100, %eax
  ret
.type aemit,@function
.align 32
aemit:
  movl %esi, %eax
  addl $200, %eax
  ret
.section .note.GNU-stack,"",@progbits
