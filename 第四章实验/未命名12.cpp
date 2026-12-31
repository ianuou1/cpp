#include <iostream>
using namespace std;

class DataType {
private:
    int type;
    char c;
    int i;
    float f;
public:
    DataType(char x) {
        type = 1;
        c = x;
    }
    DataType(int x) {
        type = 2;
        i = x;
    }
    DataType(float x) {
        type = 3;
        f = x;
    }
    void show() {
        if (type == 1)
            cout << "字符型: " << c << endl;
        else if (type == 2)
            cout << "整型: " << i << endl;
        else
            cout << "浮点型: " << f << endl;
    }
};

int main() {
    DataType d1('A');
    DataType d2(100);
    DataType d3(3.14f);

    d1.show();
    d2.show();
    d3.show();

    return 0;
}
