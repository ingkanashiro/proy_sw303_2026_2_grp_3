#ifndef CACHE_H
#define CACHE_H

#include "types.h"

int isCached(Data data);

int saveCache(Data data);

Data loadCache(Data data);

void getCPath(Data data, char* out_path, size_t max_l);

#endif