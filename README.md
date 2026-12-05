# Análisis de Esfuerzos

este proyecto esta en su version 1.0.0, listo para produccion

sirve para analizar estructuras en 2D usando nodos, barras, cargas y soportes

no se ha usado IA para programar este proyecto, todo se ha hecho a mano con bastante bastante esfuerzo entre 4 personas

---

## compilacion

windows:
```
gcc "src/*.c" -I"include" -I"lib" -I"src" -L"lib/win" -lraylib -lgdi32 -lwinmm -static -Wall -Wextra -o "bin/main.exe"
```

o tambien correr [build.bat](https://github.com/ingkanashiro/proy_sw303_2026_2_grp_3/blob/main/build.bat)

linux:
```
gcc "src/main.c" -I"lib" -L"lib/linux" -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o "bin/main" -O3
```

o tambien correr [build.sh](https://github.com/ingkanashiro/proy_sw303_2026_2_grp_3/blob/main/build.sh) (talvez funcional)

---

## ejecucion
para usarlo, correr el programa mediante
```
./bin/main.exe {input}
```

`{input}` es un archivo `.txt` que contiene la informacion sobre la estrucutra en esta forma:

### formato

ejemplo `(samples/node7.txt)`:
```
n:        ? nodos
    0 0
    4 0
    8 0
    12 0
    16 0
    4 5
    8 3
    12 5
b:        ? barras
    0 1
    1 2
    2 3
    3 4
    0 5
    5 6
    6 7
    7 4
    1 5
    2 6
    3 7
    5 2
    7 2
w:        ? cargas
    0 50
    2 60
    4 50
s:        ? apoyos
    1
    3 *
```

- `n:` contiene una lista de nodos, donde se coloca sus coordenadas enteras `x` `y` (separados por un espacio), ambas positivas en formato de plano cartesiano
- `b:` contiene una lista de barras, donde se colocan los indices de ambos nodos `n1` `n2` (separados por un espacio) los cuales conecta, comienza en indice `0`
- `w:` contiene una lista de cargas, donde se coloca el indice de un nodo al cual colocar la carga `n`, seguido de una fuerza entera positiva `w` (separados por un espacio)
- `s:` contiene dos soportes, donde se coloca el indice del nodo `n`, opcionalmente seguido de un asterisco `*` para indicar que el soporte es fijo, de no estar ningun asterico se interpreta que el soporte es movil (esto es para estructuras donde dilatacion termica no es neglibible)

como maximo se pueden colocar:
- 256 nodos
- 512 barras
- 128 cargas
- 128 apoyos (sin embargo aun no hay implementacion para mas de dos apoyos)

---

### calculo y analisis

se usara descomposicion dumage mendelsohn para optimizar el estado sistema, eliminacion gaussiana para resolver el sistema de ecuaciones y descomposicion lu para hallar determinantes

si el sistema esta balanceado y esta en equilibrio isostatico, entonces se procedera a renderizar

### output y render

se genera un archivo `report.csv` conteniendo las fuerzas calculadas para cada barra y soporte

se genera una tabla simple de las fuerzas y si sufren compresion o traccion en la terminal, similarmente con los soportes/apoyos

se abrira una ventana conteniendo una graficacion 2d de la estructura, dibujando todos los componentes, la cantidad de nodos y barras, y permitiendo observar la fuerza o indice de cada componente colocando el mouse por encima

## proyecto

este proyecto es proyecto final del curso de LP1 (Lenguajes de Programacion I) para nuestro querido profesor Herencia

si hay algun interes en este proyecto definitivamente se seguira desarrollando para soportar estructuras mas complejas, con una interfaz mas completa