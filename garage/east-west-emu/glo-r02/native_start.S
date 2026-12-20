.section .text.start,"ax",@progbits
.globl _start
.globl probe_done
_start:
    cli
    sp = 0x01C7A000
    ssp = 0x01C7C000
    call probe_main
probe_done:
    goto .
