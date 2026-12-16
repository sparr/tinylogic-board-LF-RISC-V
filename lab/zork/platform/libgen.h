/* libgen.h for dfrotz: basename, as Frotz's own my_basename (src/src/common/missing.c) */
#pragma once
char *my_basename(const char *filename);
#define basename(p) my_basename(p)
