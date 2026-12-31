int main() {
    int x;
    x = 3;
    int y;
    y = x + 7;
    x = 4;
    int z = 0;

    int zz = z = x;
    return x + y + zz + z;
}