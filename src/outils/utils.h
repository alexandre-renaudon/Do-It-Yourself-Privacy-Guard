#ifndef __UTILS_H__
#define __UTILS_H__

#include <stdio.h>

FILE* openFile(const char *fileName, const char *mode);
void closeFile(FILE* fileName);

#endif // __UTILS_H__
