#include <iostream>
using namespace std;

int main() {
    int f1 = 1, f2 = 1, f3;
    int i;
    cout << "第1个月：" << f1 << "对" << endl;
    cout << "第2个月：" << f2 << "对" << endl;
    for (i = 3; i <= 20; i++) {
        f3 = f1 + f2;
        cout << "第" << i << "个月：" << f3 << "对" << endl;
        f1 = f2;
        f2 = f3;
    }
    return 0;
}
