// The assembly tells the FPU to use 24 bits and to round towards zero, and leaves a 1 on its stack. From then on the
// slopes stay on the stack, from one row to the next.
double fpu_divide(int dividend, int divisor);
double fpu_multiply(double value, int factor);
int fpu_store_int(double value);
short fpu_store_word(double value);
double slope_u = 0;
double slope_v = 0;
double slope_d = 0;
