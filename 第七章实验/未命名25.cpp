#include <iostream>
using namespace std;

class Shape {
public:
    double getArea() {
        return 0;
    }
};

class Rectangle : public Shape {
private:
    double width, height;
public:
    Rectangle(double w, double h) {
        width = w;
        height = h;
    }
    double getArea() {
        return width * height;
    }
};

class Circle : public Shape {
private:
    double radius;
public:
    Circle(double r) {
        radius = r;
    }
    double getArea() {
        return 3.14 * radius * radius;
    }
};

class Square : public Rectangle {
public:
    Square(double side) : Rectangle(side, side) {
    }
};

int main() {
    Rectangle rect(4, 5);
    Circle cir(3);
    Square squ(4);

    cout << "Rectangle area: " << rect.getArea() << endl;
    cout << "Circle area: " << cir.getArea() << endl;
    cout << "Square area: " << squ.getArea() << endl;

    return 0;
}
