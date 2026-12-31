#include <iostream>
#include <string>
using namespace std;

void reverse(string &s) {
    if (s.length() <= 1) {
        return;
    }
    char first = s[0];
    string rest = s.substr(1);
    reverse(rest);
    s = rest + first;
}

int main() {
    string s = "hello world";
    reverse(s);
    cout << s << endl;
    return 0;
}
