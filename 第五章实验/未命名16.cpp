#include <iostream>
using namespace std;

class Complex {
private:
    double real;
    double imag;
public:
    Complex(double r = 0, double i = 0) {
        real = r;
        imag = i;
    }
    void add(Complex c) {
        real = real + c.real;
        imag = imag + c.imag;
    }
    void show() {
        cout << real;
        if (imag >= 0)
            cout << "+" << imag << "i" << endl;
        else
            cout << imag << "i" << endl;
    }
};

int main() {
    Complex c1(3, 5);
    Complex c2 = 4.5;
    c1.add(c2);
    c1.show();
    return 0;
}
