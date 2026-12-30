// What the inline assembly of this library asks of the x87 FPU, for the C++ in this folder. The assembly works with 24
// bits and rounds towards zero.

typedef unsigned __int64 Bits;

// The first 24 bits of a number that is not zero.
static double first_bits(Bits number) {
    int dropped = 0;
    while (number >> dropped >= 1 << 24) dropped++;
    return (double)(__int64)(number >> dropped << dropped);
}

// dividend / divisor. The divisor is positive.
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
    const double value = first_bits(rest / (unsigned int)divisor) * scale;
    return dividend < 0 ? -value : value;
}

// value * factor. The value comes from fpu_divide, is positive and at most 1. The product of its 24 bits with 32 more
// can be too long for a double, but not for an integer.
double fpu_multiply(double value, int factor) {
    if (factor == 0) return 0;
    double scale = 1;
    while (value < 1 << 23) {
        value *= 2;
        scale /= 2;
    }
    const Bits size = factor < 0 ? -(__int64)factor : factor;
    const double product = first_bits((Bits)value * size) * scale;
    return factor < 0 ? -product : product;
}

// FISTP with 32 bits: what does not fit becomes the smallest number.
int fpu_store_int(double value) {
    if (value > -2147483649.0 && value < 2147483648.0) return (int)value;
    return (int)0x80000000;
}

// FISTP with 16 bits: what does not fit becomes the smallest number.
short fpu_store_word(double value) {
    if (value > -32769 && value < 32768) return (short)value;
    return -32768;
}
