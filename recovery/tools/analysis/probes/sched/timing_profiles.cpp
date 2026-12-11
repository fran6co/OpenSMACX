struct Inputs {
    int a, b, c, d;
};

extern int consume(int, int, int);

int arithmetic(const Inputs& values, int divisor)
{
    const int product = values.a * values.b;
    const int quotient = values.c / divisor;
    return consume(product, quotient, values.d + 3);
}

int load_and_store(const Inputs& values, int* output)
{
    output[0] = values.a + 9;
    output[1] = values.c + 4;
    return values.b * values.d;
}

int branch(const Inputs& values)
{
    int result = values.a * values.b;
    if (values.c != 0)
        result += values.d;
    return result;
}
