__asm {
    fild delta
    fild width
    fdivp st(1), st
}
