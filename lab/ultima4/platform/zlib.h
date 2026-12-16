/* The zlib types unzip.h needs. There is no zlib: platform/unzip_none.c opens no zip files, and
   build.sh unpacks ultima4.zip on the host instead. */
#pragma once
typedef void *voidp;
typedef void *voidpf;
typedef unsigned long uLong;
typedef unsigned int uInt;
typedef unsigned char Byte, Bytef;
typedef long z_off_t;
#define ZEXPORT
#define OF(args) args
