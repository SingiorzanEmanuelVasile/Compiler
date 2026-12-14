.intel_syntax noprefix
.text
.globl testSimplePhi
testSimplePhi:
push rbp
mov rbp, rsp
sub rsp, 80
.L0_block0:
mov r10, 0
mov QWORD PTR [rbp - 8], r10
mov r10, QWORD PTR [rbp - 8]
mov QWORD PTR [rbp - 72], r10
jmp .L0_block1
.L0_block1:
mov r10, 10
mov QWORD PTR [rbp - 24], r10
mov r10, QWORD PTR [rbp - 72]
mov r11, QWORD PTR [rbp - 24]
cmp r10, r11
setl al
movzx r10, al
mov QWORD PTR [rbp - 32], r10
mov r10, QWORD PTR [rbp - 32]
test r10, r10
jne .L0_block2
jmp .L0_block3
.L0_block2:
mov r10, 1
mov QWORD PTR [rbp - 48], r10
mov r10, QWORD PTR [rbp - 72]
mov QWORD PTR [rbp - 56], r10
mov r10, QWORD PTR [rbp - 56]
mov r11, QWORD PTR [rbp - 48]
add r10, r11
mov QWORD PTR [rbp - 56], r10
mov r10, QWORD PTR [rbp - 56]
mov QWORD PTR [rbp - 72], r10
jmp .L0_block1
.L0_block3:
mov rax, QWORD PTR [rbp - 72]
leave
ret
.globl testEdgeSplitting
testEdgeSplitting:
push rbp
mov rbp, rsp
sub rsp, 64
.L1_block0:
mov r10, 10
mov QWORD PTR [rbp - 8], r10
mov r10, 5
mov QWORD PTR [rbp - 24], r10
mov r10, QWORD PTR [rbp - 8]
mov r11, QWORD PTR [rbp - 24]
cmp r10, r11
setg al
movzx r10, al
mov QWORD PTR [rbp - 32], r10
mov r10, QWORD PTR [rbp - 32]
test r10, r10
jne .L1_block1
jmp .L1_block3
.L1_block1:
mov r10, 20
mov QWORD PTR [rbp - 40], r10
mov r10, QWORD PTR [rbp - 40]
mov QWORD PTR [rbp - 56], r10
jmp .L1_block2
.L1_block2:
mov rax, QWORD PTR [rbp - 56]
leave
ret
.L1_block3:
mov r10, QWORD PTR [rbp - 8]
mov QWORD PTR [rbp - 56], r10
jmp .L1_block2
.globl testParallelCopies
testParallelCopies:
push rbp
mov rbp, rsp
sub rsp, 176
.L2_block0:
mov r10, 1
mov QWORD PTR [rbp - 8], r10
mov r10, 2
mov QWORD PTR [rbp - 16], r10
mov r10, 0
mov QWORD PTR [rbp - 24], r10
mov r10, QWORD PTR [rbp - 8]
mov QWORD PTR [rbp - 144], r10
mov r10, QWORD PTR [rbp - 24]
mov QWORD PTR [rbp - 160], r10
mov r10, QWORD PTR [rbp - 16]
mov QWORD PTR [rbp - 152], r10
jmp .L2_block1
.L2_block1:
mov r10, 1
mov QWORD PTR [rbp - 40], r10
mov r10, QWORD PTR [rbp - 160]
mov r11, QWORD PTR [rbp - 40]
cmp r10, r11
setl al
movzx r10, al
mov QWORD PTR [rbp - 48], r10
mov r10, QWORD PTR [rbp - 48]
test r10, r10
jne .L2_block2
jmp .L2_block3
.L2_block2:
mov r10, 1
mov QWORD PTR [rbp - 88], r10
mov r10, QWORD PTR [rbp - 160]
mov QWORD PTR [rbp - 96], r10
mov r10, QWORD PTR [rbp - 96]
mov r11, QWORD PTR [rbp - 88]
add r10, r11
mov QWORD PTR [rbp - 96], r10
mov r10, QWORD PTR [rbp - 96]
mov QWORD PTR [rbp - 160], r10
mov r10, QWORD PTR [rbp - 144]
mov QWORD PTR [rbp - 168], r10
mov r10, QWORD PTR [rbp - 152]
mov QWORD PTR [rbp - 144], r10
mov r10, QWORD PTR [rbp - 168]
mov QWORD PTR [rbp - 152], r10
jmp .L2_block1
.L2_block3:
mov r10, 10
mov QWORD PTR [rbp - 112], r10
mov r10, QWORD PTR [rbp - 144]
mov QWORD PTR [rbp - 120], r10
mov r10, QWORD PTR [rbp - 120]
mov r11, QWORD PTR [rbp - 112]
imul r10, r11
mov QWORD PTR [rbp - 120], r10
mov r10, QWORD PTR [rbp - 120]
mov QWORD PTR [rbp - 136], r10
mov r10, QWORD PTR [rbp - 136]
mov r11, QWORD PTR [rbp - 152]
add r10, r11
mov QWORD PTR [rbp - 136], r10
mov rax, QWORD PTR [rbp - 136]
leave
ret
.globl main
main:
push rbp
mov rbp, rsp
sub rsp, 112
.L3_block0:
call testSimplePhi
mov QWORD PTR [rbp - 8], rax
mov r10, 10
mov QWORD PTR [rbp - 16], r10
mov r10, QWORD PTR [rbp - 8]
mov r11, QWORD PTR [rbp - 16]
cmp r10, r11
setne al
movzx r10, al
mov QWORD PTR [rbp - 24], r10
mov r10, QWORD PTR [rbp - 24]
test r10, r10
jne .L3_block1
jmp .L3_block2
.L3_block1:
mov r10, 1
mov QWORD PTR [rbp - 32], r10
mov rax, QWORD PTR [rbp - 32]
leave
ret
.L3_block2:
call testEdgeSplitting
mov QWORD PTR [rbp - 40], rax
mov r10, 20
mov QWORD PTR [rbp - 48], r10
mov r10, QWORD PTR [rbp - 40]
mov r11, QWORD PTR [rbp - 48]
cmp r10, r11
setne al
movzx r10, al
mov QWORD PTR [rbp - 56], r10
mov r10, QWORD PTR [rbp - 56]
test r10, r10
jne .L3_block3
jmp .L3_block4
.L3_block3:
mov r10, 2
mov QWORD PTR [rbp - 64], r10
mov rax, QWORD PTR [rbp - 64]
leave
ret
.L3_block4:
call testParallelCopies
mov QWORD PTR [rbp - 72], rax
mov r10, 21
mov QWORD PTR [rbp - 80], r10
mov r10, QWORD PTR [rbp - 72]
mov r11, QWORD PTR [rbp - 80]
cmp r10, r11
setne al
movzx r10, al
mov QWORD PTR [rbp - 88], r10
mov r10, QWORD PTR [rbp - 88]
test r10, r10
jne .L3_block5
jmp .L3_block6
.L3_block5:
mov r10, 3
mov QWORD PTR [rbp - 96], r10
mov rax, QWORD PTR [rbp - 96]
leave
ret
.L3_block6:
mov r10, 0
mov QWORD PTR [rbp - 104], r10
mov rax, QWORD PTR [rbp - 104]
leave
ret
.section .note.GNU-stack,"",@progbits
