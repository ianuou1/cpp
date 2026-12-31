#include <iostream>
using namespace std;

int main() {
    int n, a;
    cin >> n >> a;
    int sum = 0, item = 0;
    for (int i = 1; i <= n; i++) {
        item = item * 10 + a;
        sum = sum + item;
    }
    cout << sum << endl;
    return 0;
}
