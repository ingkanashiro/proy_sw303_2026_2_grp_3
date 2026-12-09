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
// ?? HORAS GASTADAS: 37 HORAS

typedef struct GraphNode {
  int index;
  struct GraphNode** connections;
} GraphNode;

/*

static int dfs(int u, GraphNode* rows, int* vis, int* mc) {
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

// adaptado de https://rosettacode.org/wiki/Tarjan#C
// que lo adapta del pseudocodigo de wikipedia en https://en.wikipedia.org/wiki/Tarjan%27s_strongly_connected_components_algorithm
// es O(V+E) enves de la adaptacion original que era O(V*E) ya que g[u].connections proviene de un grafo bipartito reducido, donde las conexiones son unicas (injectivas? en todo caso bijectivas)
// por ende ya no recorre cada arista sino la arista necesaria
static void tj(int u, GraphNode* g, int* idx, int* low, int* on, int* stk,
  int* sp, int* tm, int* ord, int* oi, int* bs, int* bl, int* nb) {
  idx[u] = low[u] = (*tm)++;
  stk[(*sp)++] = u;
  on[u] = 1;

  for (int k = 0; g[u].connections[k] != NULL; k++) {
    int v = g[u].connections[k]->index;
    if (idx[v] < 0) {
      tj(v, g, idx, low, on, stk, sp, tm, ord, oi, bs, bl, nb);
      if (low[v] < low[u]) low[u] = low[v];
    } else if (on[v]) {
      if (idx[v] < low[u]) low[u] = idx[v];
    }
  }

  if (low[u] == idx[u]) {
    bs[*nb] = *oi;
    int cnt = 0;
    for (;;) {
      int w = stk[--(*sp)];
      on[w] = 0;
      ord[(*oi)++] = w;
      cnt++;
      if (w == u) break;
    }
    bl[*nb] = cnt;
    (*nb)++;
  }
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
  if (n <= 0) return 0;
  // validar n > 0
  // asumimos A cuadrado (confia)
  // mediante axioma de transitivdad, `determinant` tambien confia
  // !! no tocar
  GraphNode* rows = calloc(n, sizeof(GraphNode));
  GraphNode* cols = calloc(n, sizeof(GraphNode));
  GraphNode* super = calloc(n, sizeof(GraphNode));
  int* mc = malloc(n*sizeof(int));
  int* mr = malloc(n*sizeof(int));
  int* vis = calloc(n, sizeof(int));
  int* q = malloc(n*sizeof(int));
  int* from_u = malloc(n*sizeof(int));
  int* prev_u = malloc(n*sizeof(int));

  if (!rows || !cols || !super | !mc || !mr || !vis || !q || !from_u || !prev_u) {
    free(rows); free(cols); free(super); free(mc); free(mr); free(vis); free(q); free(from_u); free(prev_u);
    return 0;
  } 

  for (int i = 0; i < n; i++) {
    rows[i].index = i;
    cols[i].index = i;
    mc[i] = -1;
    mr[i] = -1;

    int deg = 0;

    for (int j = 0; j < n; j++) {
      if (fabs(A[(size_t)i * n + j]) > EPSILON) deg++;
    }
    rows[i].connections = malloc((size_t)(deg + 1) * sizeof(GraphNode*));
    if (!rows[i].connections) {
      for (int t = 0; t < i; t++) free(rows[t].connections);
      free(rows); free(cols); free(super); free(mc); free(mr); free(vis); free(q); free(from_u); free(prev_u);
      return 0;
    }
    int k = 0;
    for (int j = 0; j < n; j++) {
      if (fabs(A[i * n + j]) > EPSILON) {
        rows[i].connections[k++] = &cols[j];
        // cols[j].connections[c[j]++] = &rows[i];
      }
    }
    rows[i].connections[k] = NULL;
    // cols[i].connections = malloc((n + 1) * sizeof(GraphNode*));
  }

  // for (int i = 0; i < n; i++) {
    
    //
  // }

  // for (int j = 0; j < n; j++) cols[j].connections[c[j]] = NULL;

  // for (int i = 0; i < n; i++) mc[i] = -1;
  // mc[i] = 0;
  int matched = 0;
  for (int u = 0; u < n; u++) {
    for (int i = 0; rows[u].connections[i] != NULL; i++) {
      int v = rows[u].connections[i]->index;
      if (mc[v] < 0) {
        mc[v] = u;
        mr[u] = v;
        matched++;
        break;
      }
    } 
    // if (dfs(u, rows, vis, mc)) matched++;
  }

  for (int root = 0; root < n; root++) {
    if (mr[root] >= 0) continue;
    int qh = 0; int qt = 0;
    int mark = root + 1;
    q[qt++] = root;
    prev_u[root] = -1;
    int found_v = -1;

    while (qh < qt && found_v < 0) {
      int u = q[qh++];
      for (int k = 0; rows[u].connections[k] != NULL; k++) {
        int v = rows[u].connections[k]->index;
        if (vis[v] == mark) continue;
        vis[v] = mark;
        from_u[v] = u;
        if (mc[v] < 0) {
          found_v = v;
          break;
        }
        int nu = mc[v];
        prev_u[nu] = u;
        q[qt++] = nu;
      }
    }

    if (found_v >= 0) {
      matched++;
      int v = found_v;
      int u = from_u[v];
      while (u >= 0) {
        int next_v = mr[u];
        mc[v] = u;
        mr[u] = v;
        v = next_v;
        u = prev_u[u];
      }
    }
  }

  free(mr); free(vis); free(q); free(from_u); free(prev_u);

  if (matched < n) {
    for (int i = 0; i < n; i++) {
      free(rows[i].connections);
      // free(cols[i].connections);
    }
    free(rows); free(cols); free(super); free(mc);
    return 0;
  }


  for (int j = 0; j < n; j++) {
    super[j].index = j;
    int r = mc[j];
    int deg = 0;
    for (int k = 0; rows[r].connections[k] != NULL; k++) if (rows[r].connections[k]->index != j) deg++;
    super[j].connections = malloc((deg + 1) * sizeof(GraphNode*));
    int s = 0;
    for (int k = 0; rows[r].connections[k] != NULL; k++) {
      int v = rows[r].connections[k]->index;
      if (v != j) {
        super[j].connections[s++] = &super[v];
      }
    }
    super[j].connections[s] = NULL;
  }

  for (int i = 0; i < n; i ++) free(rows[i].connections);
  free(rows);
  free(cols);
  
  // voy implementar tarjan de manera directa nomas

  int* idx = malloc(n * sizeof(int));
  int* low = malloc(n * sizeof(int));
  int* on = calloc(n, sizeof(int));
  int* stk = malloc(n * sizeof(int));
  int* ord = malloc(n * sizeof(int));
  int* bs = malloc(n * sizeof(int));
  int* bl = malloc(n * sizeof(int));
  int* fu = malloc(n * sizeof(int));
  int* fk = malloc(n * sizeof(int));

  int sp = 0, tm = 0, oi = 0, nb = 0;
  for (int i = 0; i < n; i++) {
    idx[i] = -1;
    // on[i] = 0;
  }

  // for (int i = 0; i < n; i++) {
  //   if (idx[i] < 0) {
  //     tj(i, super, idx, low, on, stk, &sp, &tm, ord, &oi, bs, bl, &nb);
  //   } // tengo fe q si funciona
  // }

  for (int start = 0; start < n; start++) {
    if (idx[start] >= 0) continue;
    int fsp = 0;
    idx[start] = low[start] = tm++;
    stk[sp++] = start;
    on[start] = 1;
    fu[fsp] = start;
    fk[fsp] = 0;
    fsp++;

    while (fsp > 0) {
      int u = fu[fsp - 1];
      GraphNode* edge = super[u].connections[fk[fsp - 1]];
      if (edge != NULL) {
        fk[fsp - 1]++;
        int v = edge->index;
        if (idx[v] < 0) {
          idx[v] = low[v] = tm++;
          stk[sp++] = v;
          on[v] = 1;
          fu[fsp] = v;
          fk[fsp] = 0;
          fsp++;
        } else if (on[v]) {
          if (idx[v] < low[u]) low[u] = idx[v];
        }
      } else {
        fsp--;
        if (low[u] == idx[u]) {
          bs[nb] = oi;
          int cnt = 0;
          for (;;) {
            int w = stk[--sp];
            on[w] = 0;
            ord[oi++] = w;
            cnt++;
            if (w == u) break; // wuwuwu
          }
          bl[nb++] = cnt;
        }
        if(fsp > 0) {
          int p = fu[fsp - 1];
          if (low[u] < low[p]) low[p] = low[u];
        }
      }
    }
  }


  // for (int k = 0; k < n; k++) {
  // for (int i = 0; i < n; i++) {
  // printf("%d\n", super[k].connections[i]->index);
  // }
  // WHAT DO I FUCKING DO
  // FUCK
  // }
  for (int i = 0; i < n; i++) {
    // free(rows[i].connections);
    // free(cols[i].connections);
    free(super[i].connections);
  };
  free(super);
  free(idx); free(low); free(on); free(stk); free(fu); free(fk);
  
  if (debug.show_matrices) {
    printf(FDEBUG "debug:" FRESET " DM blocks (%d):", nb);
    for (int b = 0; b < nb; b++) printf(" %d", bl[b]);
    printf("\n");
  }

  // Ax = B
  // P = [...]
  //
  //     [ ]
  // Q = [ ]
  //     [ ]
  // PAQ -> triangular superior
  // O(n√m)

  // eliminacion normal, optimizada con dulmage mendelsohn (O(n√m))

  long long total_steps = 0;
  for (int b = 0; b < nb; b++) {
    long long s = bl[b];
    total_steps += (s <= 1) ? 1 : s*(s-1)/2;
  }
  long long current_step = 0;

  double* sol = calloc(n, sizeof(double));
  int* done = calloc(n, sizeof(int));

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

  double* M;
  double* rhs;
  double* bx;
  int s, st;
  printf("\x1b[?25l"); // hides cursor
  long long step_tick = (total_steps >= 100) ? (total_steps/100) : 1;
  for (int b = 0; b < nb; b++) {
    s = bl[b];
    st = bs[b];

    M = malloc((size_t)s * s * sizeof(double));
    rhs = malloc((size_t)s * sizeof(double));
    bx = malloc((size_t)s * sizeof(double));

    if (!M || !rhs || !bx) {
      free(M); free(rhs); free(bx); free(sol); free(done);
      free(ord); free(bs); free(bl); free(mc);
      printf("\x1b[?25h\n");
      return 0;
    }

    for (int r = 0; r < s; r++) {
      int row = mc[ord[st + r]];
      rhs[r] = B[row];
      for (int j = 0; j < n; j++) if (done[j] && A[row * n + j] != 0.0) rhs[r] -= A[row * n + j] * sol[j];
      for (int q = 0; q < s; q++) M[r*s+q] = A[row * n + ord[st+q]];
    }

    if (s == 1) {
      if (fabs(M[0]) < EPSILON) {
        free(M);
        free(rhs);
        free(bx);
        free(sol);
        free(done);
        free(ord);
        free(bs);
        free(bl);
        free(mc);
        printf("\x1b[?25h\n"); // shows cursor
        return 0;
      }
      sol[ord[st]] = rhs[0] / M[0]; // !! nunca cambiar xd
      done[ord[st]] = 1;

      current_step++;
      if (current_step % step_tick == 0 || current_step == total_steps) {
        double percent = (double)current_step / total_steps * 100.0;
        char bar[256];
        int pos = 0;
        int head = (int)(percent / 5.0);

        for (int progress = 0; progress < 20; progress++) {
          if (progress < head) bar[pos++] = '=';
          else if (progress == head) bar[pos++] = '>';
          else bar[pos++] = '-';
        }
        bar[pos] = '\0';
        printf("\r  [" FSUCC "%.*s" FRESET "%s] %.1f%%\033[K", (head < 20 ? head + 1 : 20), bar, (head < 19 ? bar + head + 1 : ""), percent);
        // printf("\r" FMSG "progress:" FRESET " %.1f%% (%lld/%lld)\033[K",
        // percent, current_step, total_steps);
        fflush(stdout);
      }
      free(M);
      free(rhs);
      free(bx);
      continue;
    }
    int offset = 0;
    for (int k = 0; k < s; k++) {
      int last = s - 1 - offset;

      double max = 0.0;
      int maxIdx = 0;
      // printf("[matrix] wa\n");
      for (int l = 0; l <= last; l++) {
        if (max < fabs(M[l * s + k])) {
          max = fabs(M[l * s + k]);
          maxIdx = l;
        }
      }

      // printf("[matrix] wa\n");
      if (max < EPSILON) {
        free(M);
        free(rhs);
        free(bx);
        free(sol);
        free(done);
        free(ord);
        free(bs);
        free(bl);
        free(mc);
        printf("\x1b[?25h\n"); // shows cursor
        return 0;
      }  // CU04
      // reemplazara determinant, igual ya lo hacia, es lo mejor que se puede hacer la vrd
      // nunca te olvidare determinant..

      // printf("[matrix] wa\n");

      // printf("[matrix] wa\n");
      if (maxIdx != last) {
        // printf("[matrix] wa\n");
        for (int m = k; m < s; m++) { // creo que si o si m tiene que comenzar en k
          double tmp = M[last * s + m];
          M[last * s + m] = M[maxIdx * s + m];
          M[maxIdx * s + m] = tmp;
        }
        // printf("[matrix] wa\n");
        double tmpB = rhs[last];
        rhs[last] = rhs[maxIdx];
        rhs[maxIdx] = tmpB;
        // printf("[matrix] wa\n");
      }
      for (int l = 0; l < last; l++) {
        if (M[l * s + k] != 0.0) {
          double factor = M[l * s + k] / M[last * s + k];
          for (int m = k; m < s; m++) {
            M[l * s + m] -= factor * M[last * s + m];
          }
          rhs[l] -= factor * rhs[last];
        }
        current_step++;
        if (current_step % step_tick == 0 || current_step == total_steps) {
          double percent = (double)current_step / total_steps * 100.0;
          char bar[256];
          int pos = 0;
          int head = (int)(percent / 5.0);
  
          for (int progress = 0; progress < 20; progress++) {
            if (progress < head) bar[pos++] = '=';
            else if (progress == head) bar[pos++] = '>';
            else bar[pos++] = '-';
          }
          bar[pos] = '\0';
          printf("\r  [" FSUCC "%.*s" FRESET "%s] %.1f%%\033[K", (head < 20 ? head + 1 : 20), bar, (head < 19 ? bar + head + 1 : ""), percent);
          // printf("\r" FMSG "progress:" FRESET " %.1f%% (%lld/%lld)\033[K",
          // percent, current_step, total_steps);
          fflush(stdout);
        }
      }
      offset++;
    }

    // if (total_steps == 0) {
    //   printf("\r" FRESET "[" FSUCC "=" FRESET "] 100%%");
    // }
    // printf("\x1b[?25h\n"); // shows cursor again
    // printf("\n");

    for (int i = 0; i < s; i++) {
      int col = s - 1 - i;
      double sum = 0.0;
      for (int j = col + 1; j < s; j++) {
        sum += M[i * s + j] * bx[j];
      }
      bx[col] = (rhs[i] - sum) / M[i * s + col];
    }

    for (int q = 0; q < s; q++) {
      sol[ord[st + q]] = bx[q];
      done[ord[st + q]] = 1;
    }

    free(M);
    free(rhs);
    free(bx);
  }

  printf("\r  [");
  for (int progress = 0; progress < 20; progress++) {
    printf(FSUCC "=" FRESET);
  }
  printf(FRESET "] 100.0%%\033[K");
  // printf("%d\n", n);
  printf("\x1b[?25h\n"); // shows cursor
  fflush(stdout);
  for (int i =0; i < n; i++) {
    (*x)[i] = (fabs(sol[i]) < EPSILON ? 0.0 : sol[i]);
  }

  free(sol); // creo que directamente puedo hacer *x = sol;
  free(done);
  free(ord);
  free(bs);
  free(bl);
  free(mc);
  return 1;
}
