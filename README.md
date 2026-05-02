# Tarea 1: R-tree Bulk-loading

## Integrantes del grupo


## Requisitos y ejecución

Para compilar y ejecutar el proyecto se necesita un compilador GCC y la librería matemática estándar del sistema. Los archivos de datos random.bin y europa.bin deben estar presentes en el directorio del proyecto y se pueden descargar desde el siguiente enlace: [https://github.com/claugaete/tarea1-cc4102-2026-1](https://github.com/claugaete/tarea1-cc4102-2026-1). Para compilar el proyecto se ejecutan los siguientes comandos:

```bash
make clean
make
```

Esto genera el ejecutable main. Luego, para correr el experimento completo se ejecuta:

```bash
./main
```

Esto produce los archivos resultados_construccion.csv, resultados_consultas.csv y los archivos rtree_*_16777216.bin con los árboles serializados.

Para ejecutar el notebook de gráficos se necesita Python 3 junto con Jupyter Notebook o JupyterLab. Las librerías de Python necesarias son pandas para la lectura y manipulación de los datos tabulares desde los archivos CSV, matplotlib para la generación de los gráficos, y numpy para operaciones numéricas. Estas librerías se instalan con el siguiente comando:

```bash
pip install pandas matplotlib numpy
```

Una vez instaladas, se puede abrir el notebook ejecutando:

```bash
jupyter notebook graficos.ipynb
```

Y ejecutar las celdas para generar las visualizaciones.

## Descripción del proyecto

Este proyecto implementa algoritmos de bulk-loading para R-trees, específicamente Nearest-X y STR, junto con un módulo de consultas por rango y un análisis visual de resultados. El proyecto está compuesto por archivos en C para la construcción y consulta de los árboles, un Makefile para la compilación, y un notebook de Jupyter para la generación de gráficos.

El archivo rtree.h es el header del proyecto y contiene las definiciones de las estructuras de datos principales. Define la constante B como el número máximo de hijos por nodo (204) y NODE_SIZE como el tamaño de cada nodo en bytes (4096). La estructura KeyValuePair representa un par clave-valor que almacena un MBR (rectángulo delimitador mínimo) con coordenadas x1, x2, y1, y2 junto con un índice de hijo, donde un valor de -1 indica que se trata de una hoja. La estructura Node representa un nodo del R-tree y contiene un entero k con la cantidad de hijos activos, un arreglo de B pares clave-valor, y un padding de 12 bytes para alcanzar exactamente los 4096 bytes. Además, este archivo declara los prototipos de todas las funciones implementadas en rtree.c y utilizadas en main.c.

El archivo rtree.c contiene toda la implementación de los algoritmos del R-tree. Esto incluye las funciones de I/O para leer y escribir nodos en disco (writeNode, readNode, saveTree), las funciones auxiliares para calcular MBRs (calculateMBR), verificar intersecciones entre rectángulos (intersects) y verificar si un punto está contenido en un rectángulo (contains). También implementa los dos algoritmos de bulk-loading: nearestX, que ordena los rectángulos por el centro en X y los agrupa en bloques de B elementos para construir el árbol nivel por nivel; y str, que primero ordena por X, divide en S grupos, luego ordena cada grupo por Y y subdivide en S×S nodos, construyendo también de forma recursiva. Finalmente, implementa la función rangeQuery que realiza consultas de rango rectangular recorriendo el árbol recursivamente y verificando intersecciones con los MBRs, junto con la función readPoints que carga los puntos desde los archivos binarios de datos.

El archivo main.c contiene el programa principal con los dos experimentos del proyecto. El experimento de construcción mide el tiempo de construcción del R-tree para valores de N desde 2^15 hasta 2^24, probando ambos datasets (random.bin y europa.bin) y ambos métodos (nearestx y str), guardando los resultados en el archivo resultados_construccion.csv. Además, cuando N = 2^24, serializa cada árbol construido a disco en archivos binarios para ser utilizados en el experimento de consultas. El experimento de consultas carga los árboles previamente construidos con N = 2^24 y ejecuta 100 consultas aleatorias por cada valor de s en {0.0025, 0.005, 0.01, 0.025, 0.05}, donde cada consulta es un cuadrado de lado s con coordenadas generadas aleatoriamente. Para cada consulta se mide la cantidad de I/Os y puntos retornados, calculando el promedio y la desviación estándar, y guardando los resultados en resultados_consultas.csv. La semilla del generador aleatorio está fijada en 42 para garantizar la reproducibilidad de los experimentos.

El archivo makefile define las reglas de compilación del proyecto. Utiliza gcc como compilador con las flags -Wall y -O2, y enlaza con la librería matemática -lm. Compila main.c y rtree.c por separado en archivos objeto (.o) y luego los enlaza para producir el ejecutable main. También incluye una regla clean que elimina el ejecutable, los archivos objeto, los CSV de resultados y los archivos binarios de los árboles serializados.

El archivo graficos.ipynb es un notebook de Jupyter que genera los gráficos de los resultados experimentales. Lee los archivos CSV producidos por el programa en C y genera visualizaciones del tiempo de construcción en función de N, las consultas en función de s, y comparaciones entre ambos métodos y datasets. Los gráficos se exportan en formato PDF.
