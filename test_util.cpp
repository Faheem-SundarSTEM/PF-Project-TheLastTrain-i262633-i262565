#include <iostream>
#include <cstring>
#include "util.h"
using namespace std;

int main() {
    // clampInt
    cout << clampInt(150, 0, 100) << "\n";   // expect 100
    cout << clampInt(-5, 0, 100)  << "\n";   // expect 0
    cout << clampInt(42, 0, 100)  << "\n";   // expect 42

    // trimWhitespace: the [ ] markers show exactly where the text starts and ends
    char a[] = "  hi  ";
    trimWhitespace(a);
    cout << "[" << a << "]\n";               // expect [hi]

    char b[] = "hi\r\n";
    trimWhitespace(b);
    cout << "[" << b << "]\n";               // expect [hi]

    char c[] = "   ";
    trimWhitespace(c);
    cout << "[" << c << "]\n";               // expect []

    char d[] = "";
    trimWhitespace(d);
    cout << "[" << d << "]\n";               // expect []

    char e[] = "a b";
    trimWhitespace(e);
    cout << "[" << e << "]\n";               // expect [a b]

    // stringEquals
    cout << stringEquals("hello", "hello") << "\n";  // expect 1
    cout << stringEquals("hello", "world") << "\n";  // expect 0
    cout << stringEquals("world", "hello") << "\n";  // expect 0
    cout << stringEquals("hello", "hello!") << "\n"; // expect 0

    char title[] = "Test Header";
    printHeader(title); // expect a header with "Test Header"
    clearScreen() ; // expect a blank line

}