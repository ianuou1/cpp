#include <iostream>
#include <string>
using namespace std;

class Date {
private:
    int year, month, day;
public:
    Date(int y = 2000, int m = 1, int d = 1) {
        year = y;
        month = m;
        day = d;
    }
    Date(const Date &d) {
        year = d.year;
        month = d.month;
        day = d.day;
    }
    ~Date() {}
    void input() {
        cin >> year >> month >> day;
    }
    void show() {
        cout << year << "-" << month << "-" << day;
    }
};

class Person {
private:
    int num;
    string sex;
    Date birthday;
    string idcard;
public:
    Person(int n = 0, string s = "男", int y = 2000, int m = 1, int d = 1, string id = "000000")
        : birthday(y, m, d) {
        num = n;
        sex = s;
        idcard = id;
    }
    Person(const Person &p) : birthday(p.birthday) {
        num = p.num;
        sex = p.sex;
        idcard = p.idcard;
    }
    ~Person() {}
    inline void input() {
        cout << "输入编号 性别 出生日期(年月日) 身份证号:" << endl;
        cin >> num >> sex;
        birthday.input();
        cin >> idcard;
    }
    inline void show() {
        cout << "编号:" << num << " 性别:" << sex << " 出生日期:";
        birthday.show();
        cout << " 身份证号:" << idcard << endl;
    }
};

int main() {
    Person p1;
    p1.input();
    p1.show();

    Person p2 = p1;
    p2.show();

    Person p3(1, "女", 1999, 5, 20, "123456789");
    p3.show();

    return 0;
}
