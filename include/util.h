#ifndef UTIL_H
#define UTIL_H

// Helper utilities for clamping, string comparisons, and screen control
int stringlength(const char* str);
int clampint(int val, int minVal, int maxVal);
void trimwhitespace(char* str);
bool stringequals(const char* a, const char* b);
void printheader(const char* title);
void clearscreen();
void copystring(char* dest, const char* src, int destsize);
bool parseint(const char* text, int& value);
void tolowercase(char* str);

#endif // UTIL_H
