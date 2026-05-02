// definir estructuras de datos y declarar funciones
// compartidas entre rtree.c y main.c
#ifndef RTREE_H
#define RTREE_H

#include <stdio.h>

// número máximo de hijos por nodo y
// tamaño de nodo en bytes
#define B 204  
#define NODE_SIZE 4096  

// la estructura de un par clave-valor
// contiene un MBR de 16 bytes y un
// índice de hijo de 4 bytes (-1 si es hoja)
typedef struct {
    float x1, x2, y1, y2;  
    int child_index;      
} KeyValuePair;

// la estructura de un nodo contiene
// un entero con la cantidad de hijos (1 a B)
// de 4 bytes, B pares clave-valor de 20 bytes cada uno
// y un padding de 12 bytes para llegar a 4096 bytes
typedef struct {
    int k;                              
    KeyValuePair hijos[B];             
    char pad[12];                       
} Node;

// declaracion de funciones 
void writeNode(FILE *file, Node *node, int position);
Node readNode(FILE *file, int position, int *io_count);
void saveTree(Node *nodes, int node_count, char *filename);
 
float center(float x1, float x2);
int intersects(float x1, float x2, float y1, float y2, float rx1, float rx2, float ry1, float ry2);
int contains(float x, float y, float rx1, float rx2, float ry1, float ry2);
void calculateMBR(KeyValuePair *pairs, int n, float *x1, float *x2, float *y1, float *y2);
 
void nearestX(KeyValuePair *pairs, int n, Node *nodes, int *node_count);
void str(KeyValuePair *pairs, int n, Node *nodes, int *node_count);
 
void rangeQuery(FILE *file, int node_pos, float rx1, float rx2, float ry1, float ry2, int *io_count, float *results, int *result_count);
KeyValuePair* readPoints(char *filename, int n);

#endif