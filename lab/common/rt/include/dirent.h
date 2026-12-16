/* Directories over the file archive and the files written in memory (../stdio.c). */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
struct dirent { char d_name[256]; };
typedef struct DIR DIR;
DIR *opendir(const char *path);
struct dirent *readdir(DIR *d);
int closedir(DIR *d);
#ifdef __cplusplus
}
#endif
