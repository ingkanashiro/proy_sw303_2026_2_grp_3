#include <raylib.h>
#include <string.h>

#include "../include/analysis.h"
#include "../include/input.h"
#include "../include/matrix.h"
#include "../include/modelling.h"
#include "../include/visualise.h"

#define ERROR_SYNTAX 400
#define ERROR_FORBIDDEN 403
#define ERROR_NOT_FOUND 404
#define ERROR_IM_A_TEAPOT 418
#define ERROR_UNPROCESSABLE 422
#define SUCCESS 200  // no lo podemos usar xd, retorniariamos main temprano

int main(int argc, char** argv) {

  SetTraceLogLevel(LOG_NONE);

  FILE* file;
  char path[64] = "samples/input2.txt";
  if (argc >= 2) {
    strcpy(path, argv[1]);  // !! wtf se raya con char pointer

    if (argc > 2) {
      printf(
          FWARN "warning:" FRESET " expected 1 argument, but got %d. Extra arguments will be ignored.\n",
          argc - 1);
    }
  }

  if (!getFile(&file, path)) {
    printf(FERROR "error:" FRESET " file '%s' could not be found.\n", path);
    return ERROR_NOT_FOUND;
  }

  char** raw_data = (char**)malloc(2048 * 256 * sizeof(char));
  fetchData(file, &raw_data);

  // TEST FOR RAW DATA
  // for (int i = 0; raw_data[i] != NULL; i++) {
  //     printf("%s", raw_data[i]);
  // }

  Data data = interpretData(raw_data);

  // TEST FOR INTERPRETTED DATA
  // printf("INPUT RETRIEVED:\n");
  // printf("%d\n", data.n);
  // printf("%d\n", data.b);
  // printf("%d\n", data.w);
  // printf("%d\n", data.s);

  // printf("\n\nNODES RETRIEVED:\n");
  // for (int i = 0; i < 5; i++) {
  //     printf("node %d: (%f, %f)\n", i, data.nodes[i].x, data.nodes[i].x);
  // }

  evalSystem(&data);

  // printf("fuerza de barra AB: %.2lf\n", data.bars[0].force);
  // printf("fuerza de barra AC: %.2lf\n", data.bars[1].force);
  // printf("fuerza de barra BC: %.2lf\n", data.bars[2].force);
  // printf("fuerza de barra BD: %.2lf\n", data.bars[3].force);
  // printf("fuerza de barra CD: %.2lf\n", data.bars[4].force);
  // printf("fuerza de barra CE: %.2lf\n", data.bars[5].force);
  // printf("fuerza de barra DE: %.2lf\n", data.bars[6].force);
  // printf("fuerza de reaccion x 1: %.2lf\n", data.supports[0].reaction_x);
  // printf("fuerza de reaccion y 1: %.2lf\n", data.supports[0].reaction_y);
  // #define SIX_SEVEN 67
  // printf("fuerza de reaccion x 2: %.2lf\n", data.supports[1].reaction_x);
  // printf("fuerza de reaccion y 2: %.2lf\n", data.supports[1].reaction_y);
  // printf("soporte 1 fijo?: %d\n", data.supports[0].is_fixed);
  // printf("soporte 2 fijo?: %d\n\n", data.supports[1].is_fixed);

  // printf("nodes: %d", data.n);
  // printf("bars: %d", data.b);
  // printf("supports: %d", data.s);
  // printf("weights: %d", data.w);
  if (data.n < 1 || data.b < 1 || data.s < 1) {
    printf(FERROR "error: " FRESET "system invalid, stopping process\n");
    return ERROR_NOT_FOUND;
  }
  int balanced = isBalanced(data.weights, data.w, data.supports, data.s);
  if (balanced == -1) {
    printf(
        FERROR "error:" FRESET " cannot know the state of system. amount of weights or supports might be incorrect.\n");
    return ERROR_UNPROCESSABLE;
  }

  if (balanced) {
    printf(FGREEN "success: " FRESET "the system is balanced, we proceed with rendering\n");
    drawStructure(&data);
  } else {
    printf(FWARN "warning:" FRESET " system is not balanced. system will now halt.\n");
    return ERROR_UNPROCESSABLE;
  }

  return 0;
}