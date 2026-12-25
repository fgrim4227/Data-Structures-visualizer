# Interactive Data Structures & Algorithms Visualizer (v3.0)

<div align="center">

**C++20** · **SFML 3** · **Dear ImGui** · **CMake**

[![Language: English](https://img.shields.io/badge/Language-English-blue.svg)](#english)
[![Idioma: Español](https://img.shields.io/badge/Idioma-Espa%C3%B1ol-red.svg)](#espanol)

[ 🇺🇸 Read in English ](#english) &nbsp;|&nbsp; [ 🇪🇸 Leer en Español ](#espanol)

</div>

---

<a id="english"></a>

## 🇺🇸 English

An interactive educational tool written in **C++20** to visualize **13 data structures**, **6 sorting algorithms**, and **13 graph algorithms** step by step in real time. Built with **SFML 3** for 2D rendering, **Dear ImGui** for the UI, and a modular architecture combining the **State Pattern**, **Command Queue**, an **Expression Tree (AST)** for custom comparators, and **polymorphic templates (`<int>`, `<double>`, `<std::string>`)**.

### What's New in v3.0
- **Dynamic, Resizable Hash Table (`HashTable.hpp`)**:
  - **Automatic grow & shrink with hysteresis:** by default, exceeding a **70% load factor** doubles capacity to the next prime (`7 -> 17 -> 37 -> 53`, `11 -> 23 -> 47`), and dropping below **20% load factor** after deletions shrinks to a smaller prime (`<= m/2`, floor `7`), similar to dynamic vectors.
  - Automatic compaction in open addressing when `DEL` tombstones saturate the effective threshold.
  - Visual load-factor bar (`alpha`), manual **Double (~2x)** / **Shrink (~m/2)** buttons, and configurable threshold sliders.
- **Full Graph Suite & 13 Algorithms (`GraphAlgorithms.hpp`, `GraphState.hpp`)**:
  - **Source-based Traversals:** **BFS (Breadth-First Search)** and **DFS (Depth-First Search)** with discovery/finish timestamps.
  - **Topological Sorting:** **Kahn (BFS in-degree)**, **DFS (Reversed Postorder)**, and **Reverse Topological Order (Direct DFS Postorder)** with visual cycle detection.
  - **Minimum Spanning Tree (MST):** **Kruskal (Union-Find)** and **Prim (from source node)**.
  - **Shortest Paths:** **Dijkstra**, **Bellman-Ford** (supports negative weights and detects negative cycles), **SPFA** (queue-optimized Bellman-Ford), **A\*** (with admissible 2D Euclidean heuristic), **Floyd-Warshall** (all-pairs with live interactive `d[i][j]` matrix and pivot `k`), and **DAG Shortest Path**.
  - Live interactive node dragging, Presentation mode (Slide `Prev`/`Next`), 6 educational presets (including DAG and negative cycles), and a live inspector with **Trace**, **Adjacency List**, **Adjacency Matrix**, and **Floyd-Warshall Matrix**.

### Supported Structures

#### Trees & Heaps (Reingold-Tilford Layout)
- **Binary Search Tree (BST)**, **AVL Tree**, **Treap (Tree + Heap)**, **Array-backed BST (`2i+1` / `2i+2`)**, and **Binary Heap (Min-Heap / Max-Heap)**.

#### Linear Structures
- **Dynamic Array (`2x`)**, **Stack**, **Queue**, **Singly Linked List**, **Doubly Linked List**, and **Circular Doubly Linked List (`CENT`)**.

#### Hash Tables, Graphs & Sorting
- **Dynamic Hash Table:** Separate chaining with linked lists, chaining with BSTs, Linear Probing, Quadratic Probing, and Double Hashing.
- **Graphs (13 Algorithms):** Directed/Undirected, Weighted/Unweighted.
- **Sorting (6 Algorithms):** Bubble, Selection, Insertion, Merge, Quick, and Heap Sort.

### Build & Run

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j6
./VisualizadorEstructuras
```

---

<a id="espanol"></a>

## 🇪🇸 Español

Herramienta educativa e interactiva escrita en **C++20** que permite visualizar paso a paso el funcionamiento de **13 estructuras de datos**, **6 algoritmos de ordenamiento** y **13 algoritmos de grafos** en tiempo real. Utiliza **SFML 3** para el renderizado gráfico 2D, **Dear ImGui** para la interfaz, y una arquitectura modular basada en **State Pattern**, **Command Queue**, **Expression Tree (AST)** para comparadores personalizados y **Templates polimórficos (`<int>`, `<double>`, `<std::string>`)**.

### Novedades de la v3.0
- **Tabla Hash Dinámica y Redimensionable (`HashTable.hpp`)**:
  - **Crecimiento y encogimiento automático con histéresis:** por defecto al superar **70% de carga** duplica la capacidad al siguiente primo (`7 -> 17 -> 37 -> 53`, `11 -> 23 -> 47`) y al bajar de **20% de carga** tras borrados reduce a un primo menor (`<= m/2`, piso `7`), igual que los vectores dinámicos.
  - Compactación automática en direccionamiento abierto si las tumbas `DEL` saturan el umbral efectivo.
  - Barra visual de factor de carga (`alpha`), botones manuales **Duplicar (~2x)** / **Reducir (~m/2)** y sliders configurables de umbral.
- **Suite Completa de Grafos y 13 Algoritmos (`GraphAlgorithms.hpp`, `GraphState.hpp`)**:
  - **Recorridos desde nodo origen:** **BFS (Anchura)** y **DFS (Profundidad)** con tiempos descubrimiento/finalización.
  - **Ordenamiento Topológico:** **Kahn (BFS por grado de entrada)**, **DFS (Postorden Invertido)** y **Ordenamiento Topológico Inverso (Postorden DFS directo)**, con detección visual de ciclos.
  - **Minimum Spanning Tree (MST):** **Kruskal (Union-Find)** y **Prim (desde nodo origen)**.
  - **Caminos Mínimos:** **Dijkstra**, **Bellman-Ford** (soporta pesos negativos y detecta ciclos negativos), **SPFA** (Bellman-Ford optimizado con cola), **A\*** (con heurística euclidiana 2D admisible), **Floyd-Warshall** (todos los pares con matriz interactiva `d[i][j]` en vivo y pivote `k`) y **Camino Mínimo en DAG**.
  - Arrastre interactivo de nodos en vivo, modo Presentación (Slide `Prev`/`Next`), 6 presets didácticos (incluyendo DAG y ciclos negativos) e inspector en vivo con **Traza**, **Lista de Adyacencia**, **Matriz de Adyacencia** y **Matriz Floyd-Warshall**.

### Estructuras Soportadas

#### Árboles y Heaps (Layout Reingold-Tilford)
- **Binary Search Tree (BST)**, **AVL Tree**, **Treap (Tree + Heap)**, **BST en Arreglo (`2i+1` / `2i+2`)** y **Binary Heap (Min-Heap / Max-Heap)**.

#### Estructuras Lineales
- **Arreglo Dinámico (`2x`)**, **Pila (`Stack`)**, **Cola (`Queue`)**, **Lista Simple**, **Lista Doble** y **Lista Circular Doble (`CENT`)**.

#### Hash, Grafos y Ordenamiento
- **Tabla Hash Dinámica:** Cubetas con Listas Enlazadas, Cubetas con Árboles BST, Sondeo Lineal, Sondeo Cuadrático y Doble Hashing.
- **Grafos (13 Algoritmos):** Dirigidos/No Dirigidos, Ponderados/No Ponderados.
- **Ordenamiento (6 Algoritmos):** Bubble, Selection, Insertion, Merge, Quick y Heap Sort.

### Compilación y Ejecución

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j6
./VisualizadorEstructuras
```
