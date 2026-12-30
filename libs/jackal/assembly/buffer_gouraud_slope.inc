__asm {
    fild delta
    fild span
    fdivp st(1), st
}
