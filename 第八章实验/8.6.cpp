#include <iostream>
using namespace std;

class Shape {
public:
    virtual double getArea() = 0;
    virtual double getPerim() = 0;
    virtual ~Shape() {}
};

class Rectangle : public Shape {
private:
    double length, width;
public:
    Rectangle(double l, double w) {
        length = l;
        width = w;
    }
    double getArea() {
        return length * width;
    }
    double getPerim() {
        return 2 * (length + width);
    }
};

class Circle : public Shape {
private:
    double r;
public:
    Circle(double radius) {
        r = radius;
    }
    double getArea() {
        return 3.14159 * r * r;
    }
    double getPerim() {
        return 2 * 3.14159 * r;
    }
};

class Point {
private:
    int x, y;
public:
    Point(int a = 0, int b = 0) {
        x = a;
        y = b;
    }
    Point& operator++() {
        x++;
        y++;
        return *this;
    }
    Point operator++(int) {
        Point temp = *this;
        x++;
        y++;
        return temp;
    }
    Point& operator--() {
        x--;
        y--;
        return *this;
    }
    Point operator--(int) {
        Point temp = *this;
        x--;
        y--;
        return temp;
    }
    void show() {
        cout << "(" << x << "," << y << ")" << endl;
    }
};

int main() {
    Rectangle rec(3, 4);
    Circle cir(2);

    cout << "矩形面积：" << rec.getArea() << endl;
    cout << "矩形周长：" << rec.getPerim() << endl;
    cout << "圆面积：" << cir.getArea() << endl;
    cout << "圆周长：" << cir.getPerim() << endl;

    Point p(1, 2);
    cout << "初始点：";
    p.show();

    ++p;
    cout << "前缀++后：";
    p.show();

    p++;
    cout << "后缀++后：";
    p.show();

    --p;
    cout << "前缀--后：";
    p.show();

    p--;
    cout << "后缀--后：";
    p.show();

    return 0;
}
