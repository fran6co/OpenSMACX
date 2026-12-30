// The assembly leaves the slope of the light on the stack of the FPU, from one row to the next.
double fpu_divide(int dividend, int divisor);
short fpu_store_word(double value);
double light_slope = 0;
