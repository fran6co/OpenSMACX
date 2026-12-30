// What the inline assembly of this library asks of the x87 FPU, for the C++ in this folder.

typedef unsigned __int64 Bits;

// dividend / divisor with 24 bits, rounded towards zero. The divisor is positive.
//
// A double has more bits, but its last one can be rounded up, and then the other 24 bits can be wrong too. So this
// divides integers: the dividend with 63 bits by at most 31 leaves at least 32.
double fpu_divide(int dividend, int divisor) {
    if (dividend == 0) return 0;
    Bits rest = dividend < 0 ? -(__int64)dividend : dividend;
    double scale = 1;
    while (rest < (Bits)1 << 62) {
        rest <<= 1;
        scale /= 2;
    }
    Bits quotient = rest / (unsigned int)divisor;
    int dropped = 0;
    while (quotient >> dropped >= 1 << 24) dropped++;
    const double value = (double)(__int64)(quotient >> dropped << dropped) * scale;
    return dividend < 0 ? -value : value;
}

// FISTP with 16 bits: what does not fit becomes the smallest number.
short fpu_store_word(double value) {
    if (value > -32769 && value < 32768) return (short)value;
    return -32768;
}
