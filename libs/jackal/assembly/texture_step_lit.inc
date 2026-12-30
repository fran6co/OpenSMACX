__asm {
    fmul st(1), st
    fmul st(2), st
    fmulp st(3), st
    fmul TextureRasterScale65536
    fistp TextureRasterScratch4E4.dword
    fmul TextureRasterScale65536
    fistp TextureRasterScratch4C8.dword
    fmul TextureRasterScale256
    fistp TextureRasterLightPackA.low_word
}
