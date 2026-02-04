#include "../include/ctype.h"

static bool is_between(int c, int lower, int upper) {
    return (c >= lower) && (c <= upper);
}

int isalpha(int c) {
    return is_between(c, 'a', 'z') || is_between(c, 'A', 'Z');
}

int isdigit(int c) {
    return is_between(c, '0', '9');
}

int isalnum(int c) {
    return isalpha(c) || isdigit(c);
}

int islower(int c) {
    return is_between(c, 'a', 'z');
}

int isupper(int c) {
    return is_between(c, 'A', 'Z');
}

int isspace(int c) {
    return (c == ' ') || (c == '\t') || (c == '\n') || (c == '\r') 
        || (c == '\v') || (c == '\f');
}

int toupper(int c) {
    return islower(c) ? (c - ('a' - 'A')) : c;
}

int tolower(int c) {
    return isupper(c) ? (c + ('a' - 'A')) : c;
}