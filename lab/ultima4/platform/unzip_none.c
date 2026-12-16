/* unzip.c's functions for xu4 on the guide's CPU: no zip file ever opens, so u4file.c reads the
   game's files unpacked from the image's archive (build.sh unpacks ultima4.zip). */
#include "unzip.h"

unzFile unzOpen(const char *path) { (void)path; return 0; }
int unzClose(unzFile file) { (void)file; return UNZ_PARAMERROR; }
int unzLocateFile(unzFile file, const char *name, int cs) { (void)file; (void)name; (void)cs; return UNZ_END_OF_LIST_OF_FILE; }
int unzGetCurrentFileInfo(unzFile file, unz_file_info *info, char *name, uLong namesize, void *extra,
                          uLong extrasize, char *comment, uLong commentsize)
{ (void)file; (void)info; (void)name; (void)namesize; (void)extra; (void)extrasize; (void)comment; (void)commentsize; return UNZ_PARAMERROR; }
int unzOpenCurrentFile(unzFile file) { (void)file; return UNZ_PARAMERROR; }
int unzCloseCurrentFile(unzFile file) { (void)file; return UNZ_PARAMERROR; }
int unzReadCurrentFile(unzFile file, voidp buf, unsigned len) { (void)file; (void)buf; (void)len; return UNZ_PARAMERROR; }
z_off_t unztell(unzFile file) { (void)file; return -1; }
