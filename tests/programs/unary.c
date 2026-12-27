int main() {
    int x = 2;
    int pos = +x;
    int neg = -x;
    int b_not = ~x;
    b_not = b_not & 255;
    int _not = !x;
    return b_not + neg + pos + _not;
}