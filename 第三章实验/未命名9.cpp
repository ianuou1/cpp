#include <iostream>
using namespace std;

int main() {
    int x = 1;
    int i;
    for (i = 9; i >= 1; i--) {
        x = (x + 1) * 2;
    }
    cout << x << endl;
    return 0;
}
