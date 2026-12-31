int main () {
    int a = 1;
    int b = 2;
    int c = 3;
    {
        a = 4;
        int b = a;
        int a = 5;
        {
            a = a + b;
            int b = a;
            c = a + b;

        }
    }

    return a + b + c;
}