__asm {
    fmul st(1), st
    fmulp st(2), st
    fmul TextureRasterScale65536
    fistp TextureRasterScratch4E4.dword
    fmul TextureRasterScale65536
    fistp TextureRasterScratch4C8.dword
}
