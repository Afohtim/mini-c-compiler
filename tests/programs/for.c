int main() {
    int i = 10;
    int j = 0;
    for (int i = 0; i < 10; i = i + 1) {
        j = j + i;
        int i = 1;
        j = j + i;
        {
            int i = 3;
            j = j + i;
        }
    }

    return i + j;
}