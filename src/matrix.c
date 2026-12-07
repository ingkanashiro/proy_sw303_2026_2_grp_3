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

static double determinant(double* A, int n) {
  static int z = 0;
  static int depth = 0;
  static double det_prog = 0.0;
  static double last_prog = -1.0;
  static double cur_w = 1.0;
  // printf("determinante: %d\n", n);
  if (n <= 0) return 0.0;
  if (n == 3)
    return A[0] * (A[4] * A[8] - A[5] * A[7]) -
           A[1] * (A[3] * A[8] - A[5] * A[6]) +
           A[2] * (A[3] * A[7] - A[4] * A[6]);
  if (n == 2) return A[0] * A[3] - A[1] * A[2];
  if (n == 1) return A[0];

  int track = (depth < 4);
  double parent_w = cur_w;
  double branch_w = 0.0;
  int split = 0;

  if (depth == 0) {
    det_prog = 0.0;
    last_prog = -1.0;
    parent_w = 1.0;
    cur_w = 1.0;
    printf(FMSG "log: " FRESET "calculating determinant..\n");
  }

  if (track) {
    int nz = 0;
    for (int i = 0; i < n; i++) {
      if (A[i * n + 0] >= 1e-9 || A[i * n + 0] <= -1e-9) nz++;
    }
    if (nz == 0) {
      det_prog += parent_w;
      double percent = det_prog * 100.0;
      if (percent > 100.0) percent = 100.0;
      if (det_prog - last_prog >= 0.001 || det_prog >= 0.999999) {
        last_prog = det_prog;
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
        printf(FRESET "] %.1f%%", percent);
        fflush(stdout);
      }
      if (depth == 0) printf("\n");
      return 0.0;
    }
    branch_w = parent_w / nz;
    split = (depth < 3 && n > 4);
    // printf("wa track\n");
  }
  // printf("wa depth = %d\n", depth);
  
  double s = 0;
  int j = 0;  // primera columna
  for (int i = 0; i < n; i++) {
    // printf("wa.%d\n", i);
    if (A[i * n + 0] >= 1e-9 || A[i * n + 0] <= -1e-9) {
      double B[n - 1][n - 1];

      for (int ii = 0; ii < n - 1; ii++)
        for (int jj = 0; jj < n - 1; jj++) {
          if (ii < i) {
            if (jj < j)
              B[ii][jj] = A[(ii)*n + (jj)];
            else
              B[ii][jj] = A[(ii)*n + (jj + 1)];
          } else {
            if (jj < j)
              B[ii][jj] = A[(ii + 1) * n + (jj)];
            else
              B[ii][jj] = A[(ii + 1) * n + (jj + 1)];
          }
        }
      // !! esta invertido por algun motivo el signo xd, cambiamos 1 y -1 de
      // lugar
      // !! en el ternario
      if (debug.show_matrices) {
        printf(FDEBUG "debug: " FRESET "determinants calculated: %d\n", ++z);
      }
      // printf("wa lol\n");
      
      if (track) cur_w = branch_w;
      depth++;
      s += (((i % 2) ? -1 : 1)) * A[i * n + 0] *
      determinant((double*)B, n - 1);  // carajomierda
      // printf("wa lol 2\n");
      depth--;
      if (track) {
        // printf("wa progress bar\n");

        cur_w = parent_w;
        if (!split) {
          det_prog += branch_w;
          double percent = det_prog * 100.0;
          if (percent > 100.0) percent = 100.0;
          if (det_prog - last_prog >= 0.001 || det_prog >= 0.999999) {
            last_prog = det_prog;
            printf("\r  [");
            for (int progress = 0; progress < 20; progress++) {
              printf(
                (progress <= percent / 5) 
                ? ((progress <= percent / 5)
                  ? (FSUCC ">" FRESET)
                  : (FSUCC ">" FRESET)
                ) 
                : (FRESET "-")
              );
            }
            printf(FRESET "] %.1f%%\033[K", percent);
            fflush(stdout);
          }
        }
      }
    } else {
    }
  }

  if (depth == 0) {
    printf("\r  [");
    for (int progress = 0; progress < 20; progress++) {
      printf(FSUCC ">" FRESET);
    }
    printf(FRESET "] 100.0%%\033[K\n");
    fflush(stdout);
  }

  return s;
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

  int calcDet = 0;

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
      if (current_step / total_steps < 0.5f && !calcDet) {
        calcDet = 1;
        // double det = determinant(A, n);
        // printf("%lf\n", det);
        // if (det < 1e-9 && det > -1e-9) return 0;  // CU04
      }
    }
    offset++;
  }

  if (total_steps == 0) {
    // printf("\r" FRESET "│" FPROG "000000000000000000" FRESET "│ 100%%");
    printf("\r" FRESET "[" FSUCC "=" FRESET "] 100%%");
    printf("\x1b[?25h\n"); // shows cursor again
  }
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
  return 0;
}
