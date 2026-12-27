int main() {
    int a1 = 1;
    int a2 = 2;
    int a3 = 3;
    int a4 = 4;
    int x = a1 + a2 * a3 + a4 / a2;
    int y = a3 - a2 - a1 + a3 % a2;
    int z = a1 | a1 ^ a1 & a1 >> a1 << a1;
    int w = a1 + a2 * a3;
    int xyz = a3 - a2 * a4;
    int ww = x - y - (z + w);
    int _and = a2 & a3;
    return x - y + z + w * xyz + ww + _and;
}