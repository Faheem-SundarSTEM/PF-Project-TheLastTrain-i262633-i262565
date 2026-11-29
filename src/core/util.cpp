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
bool parseRoomToken(const char* text, int& floor, int& room){
    if(text == nullptr) 
        return false;
    int i = 0;
    while (text[i] == ' ' || text[i] == '\t') i++;
    int f = 0, r = 0;
    if (text[i] == 'F' || text[i] == 'f') {
        i++;
        if (!isdigit((unsigned char)text[i])) return false;
        f = text[i++] - '0';
        if (text[i] != '-') return false;
        i++;
        if (text[i] != 'R' && text[i] != 'r') return false;
        i++;
        if (!isdigit((unsigned char)text[i])) return false;
        r = text[i++] - '0';
    } else {
        if (!isdigit((unsigned char)text[i])) return false;
        f = text[i++] - '0';
        if (text[i] != ' ' && text[i] != '-' && text[i] != ',') return false;
        while (text[i] == ' ' || text[i] == '-' || text[i] == ',') i++;
        if (!isdigit((unsigned char)text[i])) return false;
        r = text[i++] - '0';
    }
    while (text[i] == ' ' || text[i] == '\t') i++;
    if (text[i] != '\0') return false;
    if (f < 1 || f > 5 || r < 1 || r > 4) return false;
    floor = f;
    room = r;
    return true;
}
