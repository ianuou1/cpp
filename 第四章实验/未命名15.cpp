#include <iostream>
using namespace std;

class CPU {
public:
    unsigned int freq : 12;
    unsigned int word : 2;
    unsigned int core : 2;
    unsigned int thread : 1;
};

int main() {
    CPU c;
    c.freq = 3000;
    c.word = 64;
    c.core = 4;
    c.thread = 1;

    cout << "时钟频率: " << c.freq << "MHz" << endl;
    cout << "字长: " << c.word << "位" << endl;
    cout << "核数: " << c.core << endl;
    cout << "超线程: " << c.thread << endl;
    cout << "字节数: " << sizeof(CPU) << endl;

    return 0;
}
