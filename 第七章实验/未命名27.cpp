#include <iostream>
using namespace std;

struct Base1 {
    int x;
    virtual ~Base1() {}
};

struct Base2 {
    float y;
    virtual ~Base2() {}
};

struct Derived : Base1, Base2 {};

int main() {
    Derived *pd = new Derived;
    pd->x = 1;
    pd->y = 2.0f;

    Base2 *pb = pd;
    cout << pd->y << " " << pb->y << endl;

    delete pd;
    return 0;
}
