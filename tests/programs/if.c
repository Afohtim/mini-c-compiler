int main() {
    int a = 1;
    int b = 1;
    int c = 2;
    int d = 0;

    if (a > c || b < c) {
        d = d + 1;
    }

    if (1 && c > b) {
        d = d + 1;
    }

    if (0 && c > b) {
        d = d + 1;
    }

    if (a == b) {
        b = b + 1;
    }

    if (a == b) {
        a = a + 1;
    }

    if (a == b) {
        a = a + b;
    }

    return a + b + c + d;
}