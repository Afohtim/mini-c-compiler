int main() {
    int a = 1;
    int b = 0;
    int c = a && b || a;
    int d = a && b || b;
    int e = (c && d) || !(a || b);
    return a+b+c+d+e;
}