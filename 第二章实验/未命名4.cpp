#include <iostream>
using namespace std;

int main() {
    int n, temp, rev = 0;
    cin >> n;
    temp = n;
    while (temp > 0) {
        rev = rev * 10 + temp % 10;
        temp = temp / 10;
    }
    if (rev == n) {
        cout << "是回文数" << endl;
    } else {
        cout << "不是回文数" << endl;
    }
    return 0;
}
