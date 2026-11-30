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

/* DEBUG FLAGS
	The debug flags makes certain modules verbose. Flag values for each module are shown next:

	0: none
	1: physics
	2: matrices
	4: modelling
	8: visualisation

	You can also add '-g' to the input to set all debug tools on.
*/
flags debug = {0};

int main(int argc, char** argv) {
	SetTraceLogLevel(LOG_NONE);

  FILE* file;
  char path[64] = "samples/node50.txt";
  if (argc >= 2) {
    if (argc == 2) {
      if (argv[1][0] == '-' && argv[1][1] == 'g') {
        debug = (flags){1, 1, 1, 1};
      } else {
        strcpy(path, argv[1]);  // !! wtf se raya con char pointer
      }
    }

    if (argc == 3) {
      if (argv[2][0] == '-' && argv[2][1] == 'g') {
        debug = (flags){1, 1, 1, 1};
      } else {
        if (strlen(argv[2]) > 2) {
          printf(FERROR "error: " FRESET "unexpected debugging flag value.\n");
          return 1;
        }

        int flag = (strlen(argv[2]) == 1)
                       ? argv[2][0] - '0'
                       : 10 * (argv[2][1] - '0') + argv[2][0];

        if (flag < 0 || flag > 15) {
          printf(FERROR "error: " FRESET "unexpected debugging flag value.\n");
          return 1;
        }

        switch (flag) {
          case 0:
            debug = (flags){0, 0, 0, 0};
            break;
          case 1:
            debug = (flags){0, 0, 0, 1};
            break;
          case 2:
            debug = (flags){0, 0, 1, 0};
            break;
          case 3:
            debug = (flags){0, 0, 1, 1};
            break;
          case 4:
            debug = (flags){0, 1, 0, 0};
            break;
          case 5:
            debug = (flags){0, 1, 0, 1};
            break;
          case 6:
            debug = (flags){0, 1, 1, 0};
            break;
          case 7:
            debug = (flags){0, 1, 1, 1};
            break;
          case 8:
            debug = (flags){1, 0, 0, 0};
            break;
          case 9:
            debug = (flags){1, 0, 0, 1};
            break;
          case 10:
            debug = (flags){1, 0, 1, 0};
            break;
          case 11:
            debug = (flags){1, 0, 1, 1};
            break;
          case 12:
            debug = (flags){1, 1, 0, 0};
            break;
          case 13:
            debug = (flags){1, 1, 0, 1};
            break;
          case 14:
            debug = (flags){1, 1, 1, 0};
            break;
          case 15:
            debug = (flags){1, 1, 1, 1};
            break;
        }
      }
    }

    if (argc > 3) {
      printf(FWARN "warning:" FRESET
                   " expected 2 arguments, but got %d. extra arguments will be "
                   "ignored.\n",
             argc - 1);
    }
	}

	if (!getFile(&file, path)) {
		printf(FERROR "error:" FRESET " file '%s' could not be found.\n", path);
		return ERROR_NOT_FOUND;
	}

	char** raw_data = (char**)malloc(2048 * 256 * sizeof(char));
	fetchData(file, &raw_data);
	
	printf(FMSG "log: " FRESET "received data from input file.\n");

	// TEST FOR RAW DATA
	if (debug.show_modelling) {
		printf(FDEBUG "debug: " FRESET "raw data retrieved:\n");
		for (int i = 0; raw_data[i] != NULL; i++) {
			printf("\t%s", raw_data[i]);
		}
	}

	Data data = interpretData(raw_data);

	if (debug.show_modelling) {

		printf(FDEBUG "debug: " FRESET "nodes read: %d\n", data.n);
		printf(FDEBUG "debug: " FRESET "bars read: %d\n", data.b);
		printf(FDEBUG "debug: " FRESET "weights read: %d\n", data.w);
		printf(FDEBUG "debug: " FRESET "supports read: %d\n", data.s);
	
		printf(FDEBUG "debug: " FRESET "nodes retrieved:\n");
		for (int i = 0; i < 5; i++) {
			printf("\tnode %d: (%f, %f)\n", i, data.nodes[i].x, data.nodes[i].x);
		}
	}	

	evalSystem(&data);

	if (debug.show_physics) {
		// this test looks weird, it may crash the program if used wrong lol

		printf(FDEBUG "debug: " FRESET "fuerza de barra AB: %.2lf\n", data.bars[0].force);
		printf(FDEBUG "debug: " FRESET "fuerza de barra AC: %.2lf\n", data.bars[1].force);
		printf(FDEBUG "debug: " FRESET "fuerza de barra BC: %.2lf\n", data.bars[2].force);
		printf(FDEBUG "debug: " FRESET "fuerza de barra BD: %.2lf\n", data.bars[3].force);
		printf(FDEBUG "debug: " FRESET "fuerza de barra CD: %.2lf\n", data.bars[4].force);
		printf(FDEBUG "debug: " FRESET "fuerza de barra CE: %.2lf\n", data.bars[5].force);
		printf(FDEBUG "debug: " FRESET "fuerza de barra DE: %.2lf\n", data.bars[6].force);
		printf(FDEBUG "debug: " FRESET "fuerza de reaccion x 1: %.2lf\n", data.supports[0].reaction_x);
		printf(FDEBUG "debug: " FRESET "fuerza de reaccion y 1: %.2lf\n", data.supports[0].reaction_y);
		printf(FDEBUG "debug: " FRESET "fuerza de reaccion x 2: %.2lf\n", data.supports[1].reaction_x);
		printf(FDEBUG "debug: " FRESET "fuerza de reaccion y 2: %.2lf\n", data.supports[1].reaction_y);
		printf(FDEBUG "debug: " FRESET "soporte 1 fijo?: %d\n", data.supports[0].is_fixed);
		printf(FDEBUG "debug: " FRESET "soporte 2 fijo?: %d\n", data.supports[1].is_fixed);
	}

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
	printf(FMSG "log: " FRESET "checked system balance.\n");

	if (balanced) {
		printf(FMSG "log: " FRESET "the system is balanced, we proceed with rendering\n");
		drawStructure(&data);
	} else {
		printf(FWARN "warning:" FRESET " system is not balanced. system will now halt.\n");
		return ERROR_UNPROCESSABLE;
	}

	return 0;
}