int main() {
    int a = 1;
    int aa = 10;
    int b = 0;
    int c = 1;
    while (1) {
        break;
        aa = a && b;
    }
    while (a < 10) {
        a = a + 1;
        continue;
        c = a && b;
    }

    while (1) {
        { break; }
        a = a && b;
    }

    while (1) {
        if (a) { break; } else { break; }
        a = a && b;
    }

    while (1) {
        if (a) { a = a + 1; } else { break; }
        a = a + 1;
        break;
        a = a + 1;
    }

    while (1) {
        if (0) { break; } else { a = a + 1; }
        a = a + 1;
        break;
        a = a + 1;
    }

    int x = 0;
    int y = 9;

    while (x < y) {
        while (y < x + 5) {
            y = y + 2;
            break;
        }

        while (x < y) {
            x = x + 3;
            continue;
            x = 10000;
        }
        continue;

        y = -100;
    }

    return a + b + c + aa + x + y;
}