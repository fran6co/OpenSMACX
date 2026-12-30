// The assembly stops the program when the result needs more than 32 bits. This cuts it off.
result = (int)((__int64)numerator * 0x10000 / denominator);
