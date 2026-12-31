#pragma once
#include <iostream>
using namespace std;

class X;

class Y {
public:
    void g(X* p);
};

void h(X* p);

class X {
private:
    int i;
public:
    X(int a = 0) : i(a) {}
    friend void Y::g(X* p);
    friend class Z;
    friend void h(X* p);
    int getI() {
        return i;
    }
};

void Y::g(X* p) {
    p->i += 1;
}

class Z {
public:
    void f(X* p) {
        p->i += 5;
    }
};

void h(X* p) {
    p->i += 10;
}
