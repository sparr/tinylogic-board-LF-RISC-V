#pragma once
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif
#define F_OK 0
#define R_OK 4
#define W_OK 2
#define X_OK 1
int access(const char *path, int mode);
int unlink(const char *path);
int rmdir(const char *path);
char *getcwd(char *buf, size_t n);
int chdir(const char *path);
unsigned sleep(unsigned s);
int usleep(unsigned long us);
int isatty(int fd);
#ifdef __cplusplus
}
#endif
