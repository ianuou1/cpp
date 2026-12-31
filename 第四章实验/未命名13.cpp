#include <iostream>
using namespace std;

class Circle {
private:
    double radius;
public:
    Circle(double r = 0) {
        radius = r;
    }
    double getArea() {
        return 3.14159 * radius * radius;
    }
};

int main() {
    Circle c(5);
    cout << c.getArea() << endl;
    return 0;
}
