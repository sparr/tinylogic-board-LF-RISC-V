/* MIN and MAX, and PATH_MAX as MAXPATHLEN */
#pragma once
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#define MAXPATHLEN 256
#ifndef PATH_MAX
#define PATH_MAX 256
#endif
