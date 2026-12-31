#include <iostream>
using namespace std;

class SimpleCircle {
private:
    int *itsRadius;
public:
    SimpleCircle() {
        itsRadius = new int(1);
    }

    SimpleCircle(int r) {
        itsRadius = new int(r);
    }

    ~SimpleCircle() {
        delete itsRadius;
    }

    void setRadius(int r) {
        *itsRadius = r;
    }

    int getRadius() {
        return *itsRadius;
    }

    double getArea() {
        return 3.14 * (*itsRadius) * (*itsRadius);
    }

    double getGirth() {
        return 2 * 3.14 * (*itsRadius);
    }
};

int main() {
    SimpleCircle c1;
    SimpleCircle c2(5);

    cout << c1.getRadius() << " " << c1.getArea() << " " << c1.getGirth() << endl;

    c1.setRadius(3);
    cout << c1.getRadius() << " " << c1.getArea() << " " << c1.getGirth() << endl;

    cout << c2.getRadius() << " " << c2.getArea() << " " << c2.getGirth() << endl;

    return 0;
}
