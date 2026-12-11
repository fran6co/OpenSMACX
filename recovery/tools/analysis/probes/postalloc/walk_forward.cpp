extern int use(int*);

int copy_probe(int* data, int count)
{
    int result = use(data);
    int* first = data + count * 5;
    int* second = first + result;
    result += use(first);
    result += use(second);
    result += first[0] + first[1] + second[0] + second[1];
    return result;
}
