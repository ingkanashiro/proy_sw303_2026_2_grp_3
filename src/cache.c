#include <stdio.h>
#include "../include/types.h"


// adaptado de djb2
// https://stackoverflow.com/questions/7666509
// http://www.cse.yorku.ca/~oz/hash.html
static char* hash(Data data) {  // !! never change
  static char buf[32];
  unsigned long long h = 5381;

  h = ((h << 5) + h) ^ data.n ^ (data.b << 8) ^ (data.w << 16) ^ (data.s << 24);
  for (int i = 0; i < data.n; i++) {
    long long x = (long long)(data.nodes[i].x * 1000.0);
    long long y = (long long)(data.nodes[i].y * 1000.0);
    h = ((h << 5) + h) ^ (unsigned long long)x;
    h = ((h << 5) + h) ^ (unsigned long long)y;
  }
  for (int i = 0; i < data.b; i++) {
    int o = (int)(data.bars[i].origin - data.nodes);
    int d = (int)(data.bars[i].dest - data.nodes);
    h = ((h << 5) + h) ^ (((unsigned long long)o << 16) | (d & 0xFFFF));
  }
  for (int i = 0; i < data.w; i++) {
    int o = (int)(data.weights[i].origin - data.nodes);
    long long f = (long long)(data.weights[i].force * 1000.0);
    h = ((h << 5) + h) ^ (unsigned long long)(o ^ f);
  }
  for (int i = 0; i < data.s; i++) {
    int t = (int)(data.supports[i].target - data.nodes);
    h = ((h << 5) + h) ^ (unsigned long long)((t << 1) | data.supports[i].is_fixed);
  }

  snprintf(buf, sizeof(buf), "%016llx", h);
  return buf;
}

void getCPath(Data data, char* out_path, size_t max_l) {
  char* h = hash(data);
  snprintf(out_path, max_l, "cache/%s.bin", h);
}

// * no va quedar implementado por ahora
// static void removeCache(Data data) {
  // char path[256];
  // getCPath(data, path, sizeof(path));
  // remove(path);
//} // idk where to place this, we need to add a header containing the time it was written that gets checked every time main is ran

// en main:
// esta informacion esta en cache?
// si si, cargar cache
// si no, pasar un flag diciendo que debemos meterlo a cache dsps de calcular

int isCached(Data data) {
  char path[256];
  getCPath(data, path, sizeof(path));
  FILE* f = fopen(path, "rb");
  if (!f) {
    return 0;
  }

  fclose(f);
  return 1;
}

int saveCache(Data data) {
  char path[256];
  getCPath(data, path, sizeof(path));

  FILE* f = fopen(path, "wb");
  if (!f) {
    printf(FERROR "error: " FRESET "failed to open cache file '%s' for writing\n", path);
    return 0;
  }

  for (int i = 0; i < data.b; i++) {
    fwrite(&data.bars[i].force, sizeof(data.bars[i].force), 1, f);
  }
  for (int i = 0; i < data.s; i++) {
    fwrite(&data.supports[i].reaction_x, sizeof(data.supports[i].reaction_x), 1, f);
    fwrite(&data.supports[i].reaction_y, sizeof(data.supports[i].reaction_y), 1, f);
  }

  fclose(f);
  return 1;
}

Data loadCache(Data data) {
  char path[256];
  getCPath(data, path, sizeof(path));

  FILE* f = fopen(path, "rb");
  if (!f) {
    printf(FERROR "error: " FRESET "failed to open cache file '%s' for reading\n", path);
    return data;
  }

  for (int i = 0; i < data.b; i++) {
    fread(&data.bars[i].force, sizeof(data.bars[i].force), 1, f);
  }
  for (int i = 0; i < data.s; i++) {
    fread(&data.supports[i].reaction_x, sizeof(data.supports[i].reaction_x), 1, f);
    fread(&data.supports[i].reaction_y, sizeof(data.supports[i].reaction_y), 1, f);
  }

  fclose(f);
  return data;
}