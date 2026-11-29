#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
void clearScreen();
bool stringEqualsIgnoreCase(const char* a, const char* b);
// Parses "F3-R2", "f3-r2", "3 2" or "3-2". Returns false if malformed/out of range.
bool parseRoomToken(const char* text, int& floor, int& room);

#endif // UTIL_H
