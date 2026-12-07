#include "../include/matrix.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/types.h"

// !! NO TOQUES ESTE CODIGO
// !! ME COSTO UN DIA ENTERO DEMOSTRAR DULMAGE MENDELSOHN
// !! SI HAY BUGS HAY QUE VERLOS AHORITA, PORQUE EN UNA SEMANA SE ME VA OLVIDAR
// COMO HICE TODO ESTO
// ?? HORAS GASTADAS: 29 HORAS

/*
typedef struct GraphNode {
  int index;
  struct GraphNode** connections;
} GraphNode;

int dfs(int u, GraphNode* rows, int* vis, int* mc) {
  for (int k = 0; rows[u].connections[k] != NULL; k++) {
    int v = rows[u].connections[k]->index;
    if (vis[v]) continue;
    vis[v] = 1;  // FUCK it [matrix] wa\ns this
    if (mc[v] < 0 || dfs(mc[v], rows, vis, mc)) {
      mc[v] = u;
      return 1;
    }
  }
  return 0;
}
*/

void printMatrix(double* A, int n, int m) {
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < m; j++) {
      printf("\t%+.2lf", A[i * ((n != m) ? m : n) + j]);
    }
    printf("\n");
  }
}

// !! deprecated
// ** LU decomposition
double determinant(double* A, int n) {
  static int z = 0.0;
  // printf("determinante: %d\n", n);
  if (n <= 0) return 0.0;
  if (n == 3)
    return A[0] * (A[4] * A[8] - A[5] * A[7]) -
           A[1] * (A[3] * A[8] - A[5] * A[6]) +
           A[2] * (A[3] * A[7] - A[4] * A[6]);
  if (n == 2) return A[0] * A[3] - A[1] * A[2];
  if (n == 1) return A[0];

  // printf("wa depth = %d\n", depth);
  
  double* B = malloc((size_t)n * n * sizeof(double));
  double det = 1.0;
  int sw = 0; // swaps para q kanashiro no me diga nd..

  if (!B) return 0.0;
  memcpy(B, A, (size_t)n * n * sizeof(double));

  for (int k = 0; k < n; k++) {
    double max = 0.0;
    int maxIdx = k;
    for (int l = k; l < n; l++) { // <= maybe?
      if (max < fabs(B[l * n + k])) {
        max = fabs(B[l * n + k]);
        maxIdx = l;
      }
    }

    if (max == 0.0) {
      free(B);
      return 0.0;
    }

    if (maxIdx != k) {
      for (int m = k; m < n; m++) {
        double t = B[k * n + m];
        B[k * n + m] = B[maxIdx * n + m];
        B[maxIdx * n + m] = t;
      }
      sw++;
    }
    det *= B[k * n + k];

    for (int l = k + 1; l < n; l++) {
      if (B[l * n +k] == 0.0) continue;
      double factor = B[l * n + k] / B[k * n + k]; // tengo fe
      for (int m = k + 1; m < n; m++) {
        B[l * n + m] -= factor * B[k * n + m];
      }
    }
  }

  // !! esta invertido por algun motivo el signo xd, cambiamos 1 y -1 de lugar
  // !! en el ternario
  det *= ((sw % 2) ? -1 : 1);

  if (debug.show_matrices) {
    printf(FDEBUG "debug: " FRESET "determinants calculated: %d\n", ++z);
  }
  free(B);
  return det;
}

int solveSystem(double* A, double** x, double* B, int n) {
  // validar n > 0
  // asumimos A cuadrado (confia)
  // mediante axioma de transitivdad, `determinant` tambien confia
  // !! no tocar
  /*
    GraphNode rows[n];
    GraphNode cols[n];
    int c[n];

    for (int i = 0; i < n; i++) {
      rows[i].index = i;
      rows[i].connections = malloc((n + 1) * sizeof(GraphNode*));
      cols[i].index = i;
      cols[i].connections = malloc((n + 1) * sizeof(GraphNode*));
      c[i] = 0;
    }

    for (int i = 0; i < n; i++) {
      int k = 0;
      for (int j = 0; j < n; j++) {
        if (fabs(A[i * n + j]) > 1e-6) {
          rows[i].connections[k++] = &cols[j];
          cols[j].connections[c[j]++] = &rows[i];
        }
      }
      rows[i].connections[k] = NULL;
      //
    }

    for (int j = 0; j < n; j++) cols[j].connections[c[j]] = NULL;

    int mc[n];
    for (int i = 0; i < n; i++) mc[i] = -1;
    // mc[i] = 0;
    int matched = 0;
    for (int u = 0; u < n; u++) {
      int vis[n];
      for (int i = 0; i < n; i++) vis[i] = 0;  // XD
      if (dfs(u, rows, vis, mc)) matched++;
    }

    if (matched < n) return 0;

    GraphNode super[n];

    for (int j = 0; j < n; j++) {
      super[j].index = j;
      super[j].connections = malloc((n + 1) * sizeof(GraphNode*));
      int r = mc[j];
      int s = 0;
      for (int k = 0; rows[r].connections[k] != NULL; k++) {
        int v = rows[r].connections[k]->index;
        if (v != j) {
          super[j].connections[s++] = &super[v];
        }
      }
      super[j].connections[s] = NULL;
    }



    // for (int k = 0; k < n; k++) {
    // for (int i = 0; i < n; i++) {
    // printf("%d\n", super[k].connections[i]->index);
    // }
    // WHAT DO I FUCKING DO
    // FUCK
    // }
    for (int i = 0; i < n; i++) {
      free(rows[i].connections);
      free(cols[i].connections);
      free(super[i].connections);
    };
    */

  // Ax = B
  // P = [...]
  //
  //     [ ]
  // Q = [ ]
  //     [ ]
  // PAQ -> triangular superior
  // O(n√m)

  // eliminacion normal, sera optimizada con lo de arriba despues (O(n^3))
  int offset = 0;

  long long total_steps = (long long)n * (n - 1) / 2;
  long long current_step = 0;

  // * determinant existe y esta implementado pero no va tener uso, 
  // * no tiene sentido ponerlo antes por tema de precision, 
  // * y no tiene sentido ponerlo despues tampoco
  // * se calculara si es valido o no dentro del k loop, 
  // * CU04 no se reescribira, pero queda este comentario como testigo que porlas implemente LU decomp

  // double det = determinant(A, n);
  // printf("%lf\n", det);
  // if (det < 1e-9 && det > -1e-9) return 0;  // CU04

  // adios determinant....

  printf(FMSG "log: " FRESET "solving system...\n");
  for (int k = 0; k < n; k++) {
    int last = n - 1 - offset;

    double max = 0.0;
    int maxIdx = 0;
    // printf("[matrix] wa\n");
    for (int l = 0; l <= last; l++) {
      if (max < fabs(A[l * n + k])) {
        max = fabs(A[l * n + k]);
        maxIdx = l;
      }
    }

    // printf("[matrix] wa\n");
    if (max < 1e-12) return 0;  // CU04
    // reemplazara determinant, igual ya lo hacia, es lo mejor que se puede hacer la vrd
    // nunca te olvidare determinant..

    // printf("[matrix] wa\n");

    // printf("[matrix] wa\n");
    if (maxIdx != last) {
      // printf("[matrix] wa\n");
      for (int m = 0; m < n; m++) {
        double tmp = A[last * n + m];
        A[last * n + m] = A[maxIdx * n + m];
        A[maxIdx * n + m] = tmp;
      }
      // printf("[matrix] wa\n");
      double tmpB = B[last];
      B[last] = B[maxIdx];
      B[maxIdx] = tmpB;
      // printf("[matrix] wa\n");
    }
    for (int l = 0; l < last; l++) {
      double factor = A[l * n + k] / A[last * n + k];
      for (int m = 0; m < n; m++) {
        A[l * n + m] -= factor * A[last * n + m];
      }
      B[l] -= factor * B[last];

      current_step++;
      if (current_step % 50 == 0 || current_step == total_steps) {
        double percent = (double)current_step / total_steps * 100.0;
        printf("\x1b[?25l"); // hides cursor
        printf("\r  [");
        for (int progress = 0; progress < 20; progress++) {
          printf(
            (progress <= percent / 5) 
            ? ((progress == (int)percent / 5)
              ? (FSUCC ">" FRESET)
              : (FSUCC "=" FRESET)
            ) 
            : (FRESET "-")
          );
        }
        printf(FRESET "] %.1f%%\033[K", percent);

        // printf("\r" FMSG "progress:" FRESET " %.1f%% (%lld/%lld)\033[K",
        // percent, current_step, total_steps);
        fflush(stdout);
      }
    }
    offset++;
  }

  if (total_steps == 0) {
    printf("\r" FRESET "[" FSUCC "=" FRESET "] 100%%");
  }
  printf("\x1b[?25h\n"); // shows cursor again
  printf("\n");

  for (int i = 0; i < n; i++) {
    int col = n - 1 - i;
    double sum = 0.0;
    for (int j = col + 1; j < n; j++) {
      sum += A[i * n + j] * (*x)[j];
    }
    (*x)[col] = (B[i] - sum) / A[i * n + col];
  }

  // printf("%d\n", n);
  printf("\x1b[?25h\n");
  return 0;
}
