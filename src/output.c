#include "../include/output.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/types.h"

#define EPSILON 1e-4

int outputFile(Data data, int isStable) {
    const char* filename = "report.csv";
    FILE* fp = fopen(filename, "w");

    if (fp == NULL) {
        printf(FERROR "Error: " FRESET "no se pudo crear el archivo '%s'.\n", filename);
        return 0;
    }

    printf("\n" FMSG "RESULTS" FRESET "\n\n");

    printf("%-10s %-15s %-15s\n", "BARRA", "FUERZA (kN)", "ESTADO");
    printf("----------------------------------------\n");

    for (int i = 0; i < data.b; i++) {
        int origin_id = (int)(data.bars[i].origin - data.nodes);
        int dest_id   = (int)(data.bars[i].dest - data.nodes);
        double force  = data.bars[i].force;

        const char* estado;
        if (fabs(force) < EPSILON) {
            estado = "nula";
            force = 0.0;
        } else if (force > 0) {
            estado = "tracción";
        } else {
            estado = "compresión";
        }

        char barra_id[16];
        snprintf(barra_id, sizeof(barra_id), "%d:%d", origin_id, dest_id);

        printf("%-10s %-15.3lf %-15s\n", barra_id, force, estado);
    }

    printf("\n%-10s %-20s\n", "APOYO", "REACCION (kN) (x, y)");
    printf("----------------------------------------\n");
    for (int i = 0; i < data.s; i++) {
        int target_id = (int)(data.supports[i].target - data.nodes);
        printf("%-10d (%.3lf, %.3lf)\n", 
               target_id, 
               data.supports[i].reaction_x, 
               data.supports[i].reaction_y);
    }

    printf("\n" FYELLOW "VEREDICTO:" FRESET "\n");
    if (isStable) {
        printf(FSUCC "-> El sistema es estable." FRESET "\n\n");
    } else {
        printf(FERROR "-> El sistema no es estable." FRESET "\n\n");
    }

    fprintf(fp, "REPORT \n");
    fprintf(fp, "Estado del sistema: %s\n", isStable ? "EQUILIBRADO" : "NO EQUILIBRADO");
    fprintf(fp, "Cantidad de Nodos: %d\n", data.n);
    fprintf(fp, "Cantidad de Barras: %d\n", data.b);
    fprintf(fp, "Cantidad de Apoyos: %d\n", data.s);
    fprintf(fp, "Cantidad de Cargas: %d\n\n", data.w);

    fprintf(fp, "ID_Barra,Nodo_Origen,Nodo_Destino,Fuerza_kN,Estado\n");
    for (int i = 0; i < data.b; i++) {

        int origin_id = (int)(data.bars[i].origin - data.nodes);
        int dest_id   = (int)(data.bars[i].dest - data.nodes);
        double force  = data.bars[i].force;

        const char* estado;
        if (fabs(force) < EPSILON) {
            estado = "Nula";
            force = 0.0;
        } else if (force > 0) {
            estado = "Traccion";
        } else {
            estado = "Compresion";
        }

        fprintf(fp, "%d,%d,%d,%.4lf,%s\n", i, origin_id, dest_id, force, estado);
    }

    fprintf(fp, "\nID_Apoyo,Nodo,Tipo_Apoyo,Rx_kN,Ry_kN\n");
    for (int i = 0; i < data.s; i++) {
        int target_id = (int)(data.supports[i].target - data.nodes);
        const char* tipo = data.supports[i].is_fixed ? "Fijo" : "Movil";

        fprintf(fp, "%d,%d,%s,%.4lf,%.4lf\n",
                i,
                target_id,
                tipo,
                data.supports[i].reaction_x,
                data.supports[i].reaction_y);
    }

    fprintf(fp, "\nID_Carga,Nodo,Carga_Vertical_kN\n");
    for (int i = 0; i < data.w; i++) {
        int origin_id = (int)(data.weights[i].origin - data.nodes);
        fprintf(fp, "%d,%d,%.4lf\n", i, origin_id, data.weights[i].force);
    }

    fclose(fp);
    printf(FSUCC "success: " FRESET "reporte '%s' generado exitosamente.\n", filename);
    return 1;
}