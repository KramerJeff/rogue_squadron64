/* Minimal i386 _start, standing in for glibc's crt1.o, which ships in libc6-dev-i386 (not installed in the WSL
 * image). Calls __libc_start_main(main, argc, argv, init=0, fini=0, rtld_fini, stack_end); glibc >= 2.34 runs the
 * executable's init_array itself, which is what starts ASan/UBSan. */
    .text
    .globl _start
    .type _start,@function
_start:
    xorl %ebp, %ebp
    popl %esi            /* argc */
    movl %esp, %ecx      /* argv */
    andl $-16, %esp
    pushl %eax           /* pad to keep the stack 16-byte aligned at the call */
    pushl %esp           /* stack_end */
    pushl %edx           /* rtld_fini, from the dynamic linker */
    pushl $0             /* fini */
    pushl $0             /* init */
    pushl %ecx           /* argv */
    pushl %esi           /* argc */
    pushl $main
    call __libc_start_main
    hlt
    .section .note.GNU-stack,"",@progbits
