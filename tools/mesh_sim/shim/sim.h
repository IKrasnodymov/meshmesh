#pragma once
#include "LittleFS.h"
#define FILESYSTEM PreviewLittleFs
#ifndef PI
#define PI 3.14159265358979
#endif
inline char* ltoa(long v,char* out,int){sprintf(out,"%ld",v);return out;}
