# Visualizador Interactivo de Estructuras de Datos y Algoritmos (v3.0)

Herramienta educativa e interactiva escrita en **C++20** que permite visualizar paso a paso el funcionamiento de **13 estructuras de datos**, **6 algoritmos de ordenamiento** y **13 algoritmos de grafos** en tiempo real. Utiliza **SFML 3** para el renderizado grafico 2D, **Dear ImGui** para la interfaz, y una arquitectura modular basada en **State Pattern**, **Command Queue**, **Expression Tree (AST)** para comparadores personalizados y **Templates polimorficos (`<int>`, `<double>`, `<std::string>`)**.

## Novedades de la v3.0
- **Tabla Hash Dinamica y Redimensionable (`HashTable.hpp`)**:
  - **Crecimiento y encogimiento automatico con histeresis**: por defecto al superar **70% de carga** duplica la capacidad al siguiente primo (`7 -> 17 -> 37 -> 53`, `11 -> 23 -> 47`) y al bajar de **20% de carga** tras borrados reduce a un primo menor (`<= m/2`, piso `7`), igual que los vectores dinamicos.
  - Compactacion automatica en direccionamiento abierto si las tumbas `DEL` saturan el umbral efectivo.
  - Barra visual de factor de carga (`alpha`), botones manuales **Duplicar (~2x)** / **Reducir (~m/2)** y sliders configurables de umbral.
- **Suite Completa de Grafos y 13 Algoritmos (`GraphAlgorithms.hpp`, `GraphState.hpp`)**:
  - **Recorridos desde nodo origen**: **BFS (Anchura)** y **DFS (Profundidad)** con tiempos descubrimiento/finalizacion.
  - **Ordenamiento Topologico**: **Kahn (BFS por grado de entrada)**, **DFS (Postorden Invertido)** y **Ordenamiento Topologico Inverso (Postorden DFS directo)**, con deteccion visual de ciclos.
  - **Minimum Spanning Tree (MST)**: **Kruskal (Union-Find)** y **Prim (desde nodo origen)**.
  - **Caminos Minimos**: **Dijkstra**, **Bellman-Ford** (soporta pesos negativos y detecta ciclos negativos), **SPFA** (Bellman-Ford optimizado con cola), **A\*** (con heuristica euclidiana 2D admisible), **Floyd-Warshall** (todos los pares con matriz interactiva `d[i][j]` en vivo y pivote `k`) y **Camino Minimo en DAG**.
  - Arrastre interactivo de nodos en vivo, modo Presentacion (Slide `Prev`/`Next`), 6 presets didacticos (incluyendo DAG y ciclos negativos) e inspector en vivo con **Traza**, **Lista de Adyacencia**, **Matriz de Adyacencia** y **Matriz Floyd-Warshall**.

## Estructuras Soportadas

### Arboles y Heaps (Layout Reingold-Tilford)
- **Binary Search Tree (BST)**, **AVL Tree**, **Treap (Tree + Heap)**, **BST en Arreglo (`2i+1` / `2i+2`)** y **Binary Heap (Min-Heap / Max-Heap)**.

### Estructuras Lineales
- **Arreglo Dinamico (`2x`)**, **Pila (`Stack`)**, **Cola (`Queue`)**, **Lista Simple**, **Lista Doble** y **Lista Circular Doble (`CENT`)**.

### Hash, Grafos y Ordenamiento
- **Tabla Hash Dinamica**: Cubetas con Listas Enlazadas, Cubetas con Arboles BST, Sondeo Lineal, Sondeo Cuadratico y Doble Hashing.
- **Grafos (13 Algoritmos)**: Dirigidos/No Dirigidos, Ponderados/No Ponderados.
- **Ordenamiento (6 Algoritmos)**: Bubble, Selection, Insertion, Merge, Quick y Heap Sort.

## Compilacion y Ejecucion

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j6
./VisualizadorEstructuras
```
