int main() {
    int x = 0;
    int y = 1;
    int eq = x == y;
    int neq = x != y;
    int gr = x > y;
    int ls = x < y;
    int gre = x >= y;
    int lse = x <= y;
    return eq + neq + gr + ls + gre + lse;
}