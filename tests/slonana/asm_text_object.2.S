.text
.globl table
.type table,@object
.align 64
table:
.long 1,2,3,4
.size table,.-table
.text
.globl sum
.type sum,@function
sum:
  movl table+4(%rip), %eax
  addl table+12(%rip), %eax
  ret
.section .note.GNU-stack,"",@progbits
