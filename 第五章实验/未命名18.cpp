#include <iostream>
using namespace std;

class Cat {
private:
    static int numOfCats;
public:
    Cat() {
        numOfCats++;
    }
    ~Cat() {
        numOfCats--;
    }
    static int getNumOfCats() {
        return numOfCats;
    }
};

int Cat::numOfCats = 0;

int main() {
    cout << Cat::getNumOfCats() << endl;
    Cat c1;
    Cat c2;
    cout << Cat::getNumOfCats() << endl;
    {
        Cat c3;
        cout << Cat::getNumOfCats() << endl;
    }
    cout << Cat::getNumOfCats() << endl;
    return 0;
}
