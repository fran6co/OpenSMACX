__asm {
    fstcw control
    mov ax, control
    and ax, 0xfcff
    or ax, 0xc00
    mov control, ax
    fldcw control
    fld1
}
