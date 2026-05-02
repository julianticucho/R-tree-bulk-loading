#include "rtree.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// FUNCIONES PARA QSORT

// función que recibe dos punteros a KeyValuePair y retorna 1 
// si el centro del eje x del primer rectángulo es mayor que el 
// centro del eje x del segundo rectángulo, -1 si es menor y 0 
// si son iguales, posteriormente se usara como argumento para qsort
int compare_center_x(const void *a, const void *b) {
    KeyValuePair *pa = (KeyValuePair *)a;
    KeyValuePair *pb = (KeyValuePair *)b;
    float ca = (pa->x1 + pa->x2) / 2.0f;
    float cb = (pb->x1 + pb->x2) / 2.0f;
    if (ca < cb) return -1;
    if (ca > cb) return 1;
    return 0;
}

// función que recibe dos punteros a KeyValuePair y retorna 1 
// si el centro del eje y del primer rectángulo es mayor que el 
// centro del eje y del segundo rectángulo, -1 si es menor y 0 
// si son iguales, posteriormente se usara como argumento para qsort
int compare_center_y(const void *a, const void *b) {
    KeyValuePair *pa = (KeyValuePair *)a;
    KeyValuePair *pb = (KeyValuePair *)b;
    float ca = (pa->y1 + pa->y2) / 2.0f;
    float cb = (pb->y1 + pb->y2) / 2.0f;
    if (ca < cb) return -1;
    if (ca > cb) return 1;
    return 0;
}

// FUNCIONES DE I/O

// función para escribir un nodo en el archivo
// recibe un puntero al archivo, un puntero al nodo 
// y la posición en el archivo en la cual se quiere escribir
// y escribe el nodo en esa posición
void writeNode(FILE *file, Node *node, int position) {
    fseek(file, position * NODE_SIZE, SEEK_SET);
    fwrite(node, NODE_SIZE, 1, file);
}

// función para leer un nodo desde el archivo
// recibe un puntero al archivo, la posición en el archivo
// y un puntero a un contador de I/O y retorna el nodo leído
Node readNode(FILE *file, int position, int *io_count) {
    Node node;
    fseek(file, position * NODE_SIZE, SEEK_SET);
    fread(&node, NODE_SIZE, 1, file);
    (*io_count)++;
    return node;
}

// función que recibe un puntero a un arreglo de nodos, la 
// cantidad de nodos y un nombre de archivo, y escribe todos 
// los nodos secuencialmente en un archivo binario
void saveTree(Node *nodes, int node_count, char *filename) {
    FILE *file = fopen(filename, "wb");
    if (!file) {
        perror("Failed to open file for writing");
        return;
    }
    
    for (int i = 0; i < node_count; i++) {
        writeNode(file, &nodes[i], i);
    }
    
    fclose(file);
}

// FUNCIONES AUXILIARES

// función que recibe dos números y retorna el centro entre ellos
// sirve para calcular el centro de un rectángulo dado sus coordenadas
float center(float x1, float x2) { 
    return (x1 + x2) / 2.0f; 
}

// función que recibe dos rectángulos y retorna 1 si se intersectan
// y 0 si no se intersectan, sirve para determinar si un nodo del 
// R-tree intersecta con el rectángulo de consulta
int intersects(
    float x1, float x2, float y1, float y2, 
    float rx1, float rx2, float ry1, float ry2
) {
    return !(x2 < rx1 || x1 > rx2 || y2 < ry1 || y1 > ry2);
}

// función que recibe un punto y un rectángulo y retorna 1 si el punto
// está contenido dentro del rectángulo y 0 si no, sirve para determinar
// si un punto de datos está dentro del rectángulo de consulta
int contains(
    float x, float y, 
    float rx1, float rx2, 
    float ry1, float ry2
) {
    return (x >= rx1 && x <= rx2 && y >= ry1 && y <= ry2);
}

// función que recibe un arreglo de KeyValuePair y su tamaño, y calcula el
// MBR (Minimum Bounding Rectangle) que los contiene, es decir, el rectángulo 
// más pequeño que contiene a todos los rectángulos. Este MBR se utiliza para 
// construir los nodos del R-tree en el bulk-loading
void calculateMBR(
    KeyValuePair *pairs, int n, 
    float *x1, float *x2, 
    float *y1, float *y2
) {
    if (n == 0) return;
    *x1 = pairs[0].x1; *x2 = pairs[0].x2;
    *y1 = pairs[0].y1; *y2 = pairs[0].y2;
    for (int i = 1; i < n; i++) {
        if (pairs[i].x1 < *x1) *x1 = pairs[i].x1;
        if (pairs[i].x2 > *x2) *x2 = pairs[i].x2;
        if (pairs[i].y1 < *y1) *y1 = pairs[i].y1;
        if (pairs[i].y2 > *y2) *y2 = pairs[i].y2;
    }
}

// BULK-LOADING

// Nearest-X
// función que recibe un arreglo de KeyValuePair, su tamaño, un arreglo de nodos
// y un puntero a un contador de nodos, y construye el R-tree utilizando el método
// de Nearest-X
void nearestX(KeyValuePair *pairs, int n, Node *nodes, int *node_count) {
    if (n == 0) return;
    
    // 1. ordenar los rectángulos según la coordenada x del centro del rectángulo,
    // esto se hace para agrupar rectángulos cercanos en el mismo nodo
    qsort(pairs, n, sizeof(KeyValuePair), compare_center_x);
    
    // 2. calcular el número de nodos necesarios para almacenar los
    // rectángulos (n/b), cada nodo puede almacenar hasta B rectángulos
    int num_nodes = (n + B - 1) / B;  // ceil(n/B)
    
    // 3. guardar los rectángulos en los nodos escribiendo en el vector de nodos,
    // se empieza a escribir desde el índice 1 si el árbol está vacío, o desde el 
    // contador de nodos actual si ya hay nodos, no se escribe en el nodo 0 porque 
    // este se reserva para la raíz
    int start_idx = (*node_count == 0) ? 1 : *node_count;
    for (int i = 0; i < num_nodes; i++) {
        int start = i * B;
        int end = (start + B < n) ? start + B : n;
        int count = end - start;
        
        nodes[start_idx + i].k = count;
        for (int j = 0; j < count; j++) {
            nodes[start_idx + i].hijos[j] = pairs[start + j];
        }
    }
    *node_count = start_idx + num_nodes;
    
    // 4. para cada nodo creado, calcular su MBR y guardarlo en un nuevo arreglo de 
    // KeyValuePair, también se guarda el índice del nodo hijo en el nuevo arreglo 
    KeyValuePair *new_pairs = malloc(num_nodes * sizeof(KeyValuePair));
    for (int i = 0; i < num_nodes; i++) {
        calculateMBR(nodes[start_idx + i].hijos, nodes[start_idx + i].k,
                     &new_pairs[i].x1, &new_pairs[i].x2,
                     &new_pairs[i].y1, &new_pairs[i].y2);
        new_pairs[i].child_index = start_idx + i;
    }
    
    // 5. si el número de nodos creados es menor o igual a B, entonces se pueden guardar
    // directamente en la raíz, si no, se llama recursivamente a nearestX, generando un
    // nuevo nivel del árbol, hasta que el número de nodos sea menor o igual a B
    if (num_nodes <= B) {
        nodes[0].k = num_nodes;
        for (int i = 0; i < num_nodes; i++) {
            nodes[0].hijos[i] = new_pairs[i];
        }
    } else {
        nearestX(new_pairs, num_nodes, nodes, node_count);
    }
    
    free(new_pairs);
}

// STR
// función que recibe un arreglo de KeyValuePair, su tamaño, un arreglo de nodos,
// y un puntero a un contador de nodos, y construye el R-tree utilizando STR
void str(KeyValuePair *pairs, int n, Node *nodes, int *node_count) {
    if (n == 0) return;
    
    // 1. ordenar los rectángulos según la coordenada x del centro del rectángulo, esto se hace
    // para agrupar rectángulos cercanos en el mismo nodo
    qsort(pairs, n, sizeof(KeyValuePair), compare_center_x);
    
    // 2. calcular el número de grupos (S=sqrt(n/B)) en los cuales se divide 
    // el arreglo de rectángulos para construir los nodos 
    int S = (int)ceil(sqrt((double)n / B));
    
    // 3. para cada grupo, ordenar por la coordenada y del centro del 
    // rectángulo, y luego dividir en S subgrupos, en total se crean S**2 
    // nodos, cada nodo se llena con los rectángulos del subgrupo correspondiente
    int node_idx = (*node_count == 0) ? 1 : *node_count;
    int total_nodes = 0;

    for (int g = 0; g < S; g++) {
        int group_start = g * (n / S);
        int group_end = (g == S - 1) ? n : (g + 1) * (n / S);
        int group_size = group_end - group_start;
        
        qsort(&pairs[group_start], group_size, sizeof(KeyValuePair), compare_center_y);
        
        for (int sg = 0; sg < S; sg++) {
            int sub_start = group_start + sg * (group_size / S);
            int sub_end = (sg == S - 1) ? group_end : group_start + (sg + 1) * (group_size / S);
            int count = sub_end - sub_start;
            
            if (count > 0) {
                nodes[node_idx].k = count;
                for (int j = 0; j < count; j++) {
                    nodes[node_idx].hijos[j] = pairs[sub_start + j];
                }
                node_idx++;
                total_nodes++;
            }
        }
    }
    *node_count = node_idx;
    
    // 4. para cada nodo creado, calcular su MBR y guardarlo en un nuevo arreglo de 
    // KeyValuePair, también se guarda el índice del nodo hijo en el nuevo arreglo
    int start_idx = (*node_count == 0) ? 1 : *node_count - total_nodes;
    KeyValuePair *new_pairs = malloc(total_nodes * sizeof(KeyValuePair));
    for (int i = 0; i < total_nodes; i++) {
        calculateMBR(nodes[start_idx + i].hijos, nodes[start_idx + i].k,
                     &new_pairs[i].x1, &new_pairs[i].x2,
                     &new_pairs[i].y1, &new_pairs[i].y2);
        new_pairs[i].child_index = start_idx + i;
    }
    
    // 5. si el número de nodos creados es menor o igual a B, entonces se pueden guardar
    // directamente en la raíz, si no, se llama recursivamente a str, generando un nuevo 
    // nivel del árbol, hasta que el número de nodos sea menor o igual a B
    if (total_nodes <= B) {
        nodes[0].k = total_nodes;
        for (int i = 0; i < total_nodes; i++) {
            nodes[0].hijos[i] = new_pairs[i];
        }
    } else {
        str(new_pairs, total_nodes, nodes, node_count);
    }
    
    free(new_pairs);
}

// CONSULTAS

// función recursiva que recibe puntero a un archivo, la posición del nodo, 
// el rectángulo de consulta, un contador de I/Os, un arreglo para guardar 
// los resultados y un contador de resultados
void rangeQuery(
    FILE *file, int node_pos, 
    float rx1, float rx2, 
    float ry1, float ry2, 
    int *io_count, float *results, 
    int *result_count
) {
    // verificar si el nodo es hoja o no, para esto se lee 
    // el nodo y se verifica si alguno de sus hijos tiene un 
    // índice de hijo distinto a -1, lo que indicaría que es 
    // un nodo interno
    Node node = readNode(file, node_pos, io_count);
    int is_leaf = 1;
    for (int i = 0; i < node.k && is_leaf; i++) {
        if (node.hijos[i].child_index != -1) {
            is_leaf = 0;
        }
    }
    
    // si es hoja, se verifica si cada punto de datos está dentro 
    // del rectángulo de consulta, y si es así, se guarda en el 
    // arreglo de resultados
    if (is_leaf) {
        for (int i = 0; i < node.k; i++) {
            float x = center(node.hijos[i].x1, node.hijos[i].x2);
            float y = center(node.hijos[i].y1, node.hijos[i].y2);
            if (contains(x, y, rx1, rx2, ry1, ry2)) {
                results[(*result_count) * 2] = x;
                results[(*result_count) * 2 + 1] = y;
                (*result_count)++;
            }
        }
    // si no es hoja, se verifica si cada hijo del nodo intersecta 
    // con el rectángulo de consulta, y si es así, se llama recursivamente a
    // rangeQuery para ese hijo
    } else {
        for (int i = 0; i < node.k; i++) {
            if (intersects(node.hijos[i].x1, node.hijos[i].x2, 
                          node.hijos[i].y1, node.hijos[i].y2,
                          rx1, rx2, ry1, ry2)) {
                rangeQuery(file, node.hijos[i].child_index, rx1, rx2, ry1, ry2,
                          io_count, results, result_count);
            }
        }
    }
}

// función que recibe un nombre de archivo y la cantidad de puntos a leer,
// y retorna un arreglo de KeyValuePair con los puntos leídos, esto sirve 
// para cargar los puntos de datos desde un archivo binario
KeyValuePair* readPoints(char *filename, int n) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        perror("Failed to open file for reading");
        return NULL;
    }
    
    KeyValuePair *points = malloc(n * sizeof(KeyValuePair));
    if (!points) {
        perror("Failed to allocate memory for points");
        fclose(file);
        return NULL;
    }
    
    for (int i = 0; i < n; i++) {
        float x, y;
        if (fread(&x, sizeof(float), 1, file) != 1 ||
            fread(&y, sizeof(float), 1, file) != 1) {
            perror("Failed to read point from file");
            free(points);
            fclose(file);
            return NULL;
        }
        points[i].x1 = x;
        points[i].x2 = x; 
        points[i].y1 = y;
        points[i].y2 = y; 
        points[i].child_index = -1;  
    }
    
    fclose(file);
    return points;
}