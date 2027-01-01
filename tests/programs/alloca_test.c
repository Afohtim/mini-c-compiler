int main() {
    int sum = 0;
    for (int i = 0; i < 5000000; i = i + 1) {
        int x = i % 3;
        sum = sum + x;
    }
    return sum % 256;
}