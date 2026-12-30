__asm {
    fild du
    fild span
    fdivr st, st(3)
}
