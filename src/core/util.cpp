#include "util.h"
#include <cstring>
#include <cctype>
#include <iostream>
using namespace std;
// Primitive helper utilities, clamping, and screen control

int clampInt(int val, int minVal, int maxVal){
    if(val < minVal) 
        return minVal;
    if(val > maxVal) 
        return maxVal;
    return val;
}
void trimWhitespace(char* str) {
    if (str == nullptr) return;
    int len = strlen(str);
    while(len > 0 && isspace(str[len - 1])){
        str[--len] = '\0';
    }
    int start = 0;
    while(str[start] != '\0' && isspace(str[start])) 
        start++;
    if (start > 0) {
        int i = 0;
        while (str[start + i] != '\0'){ 
            str[i] = str[start + i]; 
            i++; 
        }
        str[i] = '\0';
    }
}

bool stringEquals(const char* a, const char* b){
    if(a == nullptr || b == nullptr) return false;
    return strcmp(a, b) == 0;
}
bool stringEqualsIgnoreCase(const char* a, const char* b){
    if(a == nullptr || b == nullptr) return false;
    int i = 0;
    while(a[i] != '\0' && b[i] != '\0') {
        if(tolower(a[i]) != tolower(b[i])) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}


void printHeader(const char* title) {
    cout << "\n=== " << title << " ===\n";
}

void clearScreen() {
    cout << "\n";
}
