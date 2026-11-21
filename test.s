.intel_syntax noprefix
.text
.globl main
main:
push rbp
mov rbp, rsp
sub rsp, 16
.L0_block0:
mov r10, 42
mov QWORD PTR [rbp - 8], r10
mov rax, QWORD PTR [rbp - 8]
leave
ret
.section .note.GNU-stack,"",@progbits
