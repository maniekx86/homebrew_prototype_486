#ifndef _CTYPE_H
#define _CTYPE_H

#include <stdint.h>
#include <stdbool.h>

int isalpha(int c);
int isdigit(int c);
int isalnum(int c);
int islower(int c);
int isupper(int c);
int isspace(int c);
int toupper(int c);
int tolower(int c);

#endif // _CTYPE_H