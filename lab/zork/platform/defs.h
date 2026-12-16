/* Frotz's generated defs.h (src/Makefile, target common_defines) for the guide's CPU */
#ifndef COMMON_DEFINES_H
#define COMMON_DEFINES_H
#define VERSION "2.56pre"
#define RELEASE_NOTES "Development release."
#define NO_BLORB
#define NO_SOUND
#define NO_GRAPHICS
#define NO_TRUECOLOUR
#define UNIX
#define MAX_UNDO_SLOTS 25
#define MAX_FILE_NAME 80
#define TEXT_BUFFER_SIZE 512
#define INPUT_BUFFER_SIZE 200
#define STACK_SIZE 1024
#define NO_UCONTEXT_H
#define NO_EXECINFO_H
#define DISABLE_FORMATS
#define NO_BASENAME
#include <string.h>   /* missing.c uses strrchr for my_basename */
#endif
