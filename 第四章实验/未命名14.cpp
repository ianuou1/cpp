#include <iostream>
using namespace std;

class Tree {
private:
    int ages;
public:
    Tree(int a = 0) {
        ages = a;
    }
    void grow(int years) {
        ages += years;
    }
    void age() {
        cout << ages << endl;
    }
};

int main() {
    Tree t(10);
    t.age();
    t.grow(5);
    t.age();
    return 0;
}
