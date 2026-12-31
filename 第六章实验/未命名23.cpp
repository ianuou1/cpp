#include <iostream>
#include <string>
using namespace std;

int countLetters(string s) {
    int count = 0;
    for (int i = 0; i < s.length(); i++) {
        if ((s[i] >= 'a' && s[i] <= 'z') || (s[i] >= 'A' && s[i] <= 'Z')) {
            count++;
        }
    }
    return count;
}

int main() {
    string s;
    cout << "please input a sentence:" << endl;
    getline(cin, s);
    cout << "letters: " << countLetters(s) << endl;
    return 0;
}
