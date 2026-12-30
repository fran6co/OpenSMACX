{
    const double inverse = fpu_divide(1, span);
    slope_u = fpu_multiply(inverse, du);
    slope_v = fpu_multiply(inverse, dv);
    slope_d = fpu_multiply(inverse, dd);
}
