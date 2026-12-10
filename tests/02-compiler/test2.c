int add(int a, int b) {
    return a + b;
}

int main() {
    int i = 0;
    int sum = 0;
    while (i < 5) {
        sum = sum + add(i, 2);
        i = i + 1;
    }
    if (sum == 20) return -1;
    else return sum;
}
