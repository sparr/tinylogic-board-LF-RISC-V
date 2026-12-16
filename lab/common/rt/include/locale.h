#pragma once
#include <stddef.h>
#define LC_ALL 0
#define LC_CTYPE 1
#define LC_NUMERIC 2
char *setlocale(int cat, const char *loc);
