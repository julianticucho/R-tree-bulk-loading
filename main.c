#include "rtree.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

// función para generar un número aleatorio entre 0 y 1
// usando la función rand(), esto se usa para generar 
// consultas aleatorias en el experimento de consultas
double random_double() {
    return (double)rand() / RAND_MAX;
}

// EXPERIMENTO DE CONSTRUCCIÓN: por cada N de 2**15 a 2**24 se 
// hace lo siguiente: por cada dataset (random.bin y europa.bin) y 
// por cada método (nearestx y str), se lee el archivo de puntos,
// se construye el R-tree utilizando el método correspondiente, 
// y se mide el tiempo de construcción y la cantidad de nodos creados,
// finalmente se guardan los resultados en un archivo CSV
void experimento_construccion() {
    // se abre un archivo CSV para guardar los resultados, 
    // y se definen los datasets y los métodos
    FILE *csv = fopen("resultados/resultados_construccion.csv", "w");
    fprintf(csv, "N,dataset,metodo,tiempo_segundos,nodos\n");
    char *datasets[] = {"random.bin", "europa.bin"};
    char *metodos[] = {"nearestx", "str"};

    // por cada N de 2^15 a 2^24, por cada dataset y por cada método
    for (int exp = 15; exp <= 24; exp++) {
        int n = 1 << exp;  // 2^exp
        printf("\n=== N = %d (2^%d) ===\n", n, exp);
        for (int d = 0; d < 2; d++) {
            for (int m = 0; m < 2; m++) {
                // se lee el archivo de puntos, se reserva memoria
                // para los nodos y se mide el tiempo de inicio
                printf("Dataset: %s, Método: %s\n", datasets[d], metodos[m]);
                KeyValuePair *points = readPoints(datasets[d], n);
                if (!points) {
                    printf("Error al leer puntos\n");
                    continue;
                }
                int max_nodes = n / B + n / (B * B) + 500;
                Node *nodes = malloc(max_nodes * sizeof(Node));
                if (!nodes) {
                    printf("Error al asignar memoria para nodos\n");
                    free(points);
                    continue;
                }
                int node_count = 0;
                clock_t start = clock();
                
                // se construye el R-tree utilizando el método correspondiente
                // y se mide el tiempo de fin, luego se calcula el tiempo de 
                // construcción en segundos
                if (strcmp(metodos[m], "nearestx") == 0) {
                    nearestX(points, n, nodes, &node_count);
                } else {
                    str(points, n, nodes, &node_count);
                }
                clock_t end = clock();
                double tiempo = ((double)(end - start)) / CLOCKS_PER_SEC;
                
                // se guardan los resultados en el archivo CSV y se imprimen 
                // por consola, también se guarda el árbol en disco si N = 2^24 
                // para usarlo en el experimento de consultas
                fprintf(csv, "%d,%s,%s,%.6f,%d\n", n, datasets[d], metodos[m], tiempo, node_count);
                printf("  Tiempo: %.3f s, Nodos: %d\n", tiempo, node_count);
                if (n == (1 << 24)) {
                    char filename[256];
                    sprintf(filename, "resultados/rtree_%s_%s_%d.bin", datasets[d], metodos[m], n);
                    saveTree(nodes, node_count, filename);
                }
                free(points);
                free(nodes);
            }
        }
    }
    
    fclose(csv);
}

// EXPERIMENTO DE CONSULTAS: se usaran los 4 R-trees guardados con N = 2^24, 
// de la parte anterior, por cada valor de s = {0.0025, 0.005, 0.01, 0.025, 0.05}
// se generan 100 consultas aleatorias, cada consulta es un cuadrado de lado s
// para cada consulta se mide la cantidad de I/Os realizadas y la cantidad de puntos
// retornados, finalmente se calcula el promedio y la desviación estándar de los resultados
// y se guardan los resultados en un archivo CSV
void experimento_consultas() {
    // se define N = 2^24, los valores de s, el número de consultas, 
    // los datasets y los métodos, y se abre un archivo CSV para 
    // guardar los resultados
    int n = 1 << 24;  
    double s_values[] = {0.0025, 0.005, 0.01, 0.025, 0.05};
    int num_s = 5;
    int num_consultas = 100;
    char *datasets[] = {"random.bin", "europa.bin"};
    char *metodos[] = {"nearestx", "str"};
    FILE *csv = fopen("resultados/resultados_consultas.csv", "w");
    fprintf(csv, "dataset,metodo,s,ios_promedio,puntos_promedio,puntos_desviacion\n");
    
    // por cada dataset y por cada método 
    for (int d = 0; d < 2; d++) {
        for (int m = 0; m < 2; m++) {
            printf("\n=== Consultas: %s, %s ===\n", datasets[d], metodos[m]);
            
            // se abre el archivo del R-tree construido en el experimento 
            // anterior, y se generan las consultas aleatorias
            char filename[256];
            sprintf(filename, "resultados/rtree_%s_%s_%d.bin", datasets[d], metodos[m], n);            
            FILE *tree_file = fopen(filename, "rb");
            if (!tree_file) {
                printf("Error: No se encontró %s. Ejecuta primero experimento_construccion().\n", filename);
                continue;
            }
            
            // se asigna memoria para los resultados una sola vez
            // fuera del loop, ya que n*2*sizeof(float) es ~128MB
            // y asignar/liberar por cada consulta causa fragmentación
            float *results = malloc(n * 2 * sizeof(float));
            if (!results) {
                printf("Error al asignar memoria para resultados\n");
                fclose(tree_file);
                continue;
            }

            // por cada consulta aleatoria, se genera un cuadrado de 
            // lado s con coordenadas aleatorias, luego se llama a la
            // función rangeQuery para ejecutar la consulta
            for (int s_idx = 0; s_idx < num_s; s_idx++) {
                double s = s_values[s_idx];
                printf("s = %.4f: ", s);
                
                // se van a acumular los resultados de I/Os y puntos para 
                // cada consulta, esto para luego calcular el promedio y la 
                // desviación estándar de los resultados
                long total_ios = 0;
                long total_puntos = 0;
                long puntos_cuadrado = 0;  
                
                for (int c = 0; c < num_consultas; c++) {
                    double x_min = random_double() * (1.0 - s);
                    double y_min = random_double() * (1.0 - s);
                    double x_max = x_min + s;
                    double y_max = y_min + s;
                    
                    int io_count = 0;
                    int result_count = 0;
                    
                    rangeQuery(tree_file, 0, x_min, x_max, y_min, y_max, 
                              &io_count, results, &result_count);
                    
                    total_ios += io_count;
                    total_puntos += result_count;
                    puntos_cuadrado += result_count * result_count;
                    
                    fseek(tree_file, 0, SEEK_SET);
                }
                
                // se calculan los promedios y la desviación estándar
                // de los resultados, y se guardan en el archivo CSV y 
                // se imprimen por consola
                double ios_promedio = (double)total_ios / num_consultas;
                double puntos_promedio = (double)total_puntos / num_consultas;
                double varianza = (puntos_cuadrado / (double)num_consultas) - (puntos_promedio * puntos_promedio);
                if (varianza < 0) varianza = 0;
                double desviacion = sqrt(varianza);
                
                fprintf(csv, "%s,%s,%.4f,%.2f,%.2f,%.2f\n", 
                        datasets[d], metodos[m], s, ios_promedio, puntos_promedio, desviacion);
                printf("I/Os: %.1f, Puntos: %.1f (±%.1f)\n", ios_promedio, puntos_promedio, desviacion);
            }
            
            free(results);
            fclose(tree_file);
        }
    }
    fclose(csv);
}

int main(int argc, char *argv[]) {
    srand(5);
    printf("\n=== EXPERIMENTO DE CONSTRUCCIÓN ===\n");
    experimento_construccion();
    printf("\n=== EXPERIMENTO DE CONSULTAS ===\n");
    experimento_consultas();
    return 0;
}