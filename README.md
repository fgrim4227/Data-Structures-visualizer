# Visualizador Interactivo de Estructuras de Datos y Algoritmos

Herramienta educativa e interactiva escrita en **C++20** que permite visualizar paso a paso el funcionamiento de **10 estructuras de datos** y **6 algoritmos de ordenamiento** en tiempo real. Utiliza **SFML 3** para el renderizado gráfico 2D, **ImGui** para la interfaz, y una arquitectura modular basada en **State Pattern**, **Command Queue**, **Expression Tree (AST)** para comparadores personalizados y **Templates polimórficos (`<int>`, `<double>`, `<std::string>`)**.

## Estructuras y Algoritmos Soportados

### Estructuras No Lineales (Árboles)
- **Binary Search Tree (BST)**: Inserción, búsqueda, borrado por sucesor y por predecesor in-order, layout automático sin solapamientos y sliders de espaciado.
- **AVL Tree (Auto-balanceado)**: Muestra altura (`h`) y factor de balance (`bf`) en cada nodo, animando paso a paso rotaciones simples (`LL`, `RR`) y dobles (`LR`, `RL`).
- **Treap (Tree + Heap)**: Claves + prioridades aleatorias (`P`), rotaciones por prioridad paso a paso y dos modos de borrado (*Tradicional/Merge* y *Split/Merge*).
- **BST en Arreglo (BST Array)**: Vista dual sincronizada que dibuja simultáneamente el árbol binario (`[i]`) y su representación contigua en memoria (`izq = 2i+1`, `der = 2i+2`), iluminando ambos en paralelo.

### Estructuras Lineales
- **Arreglo Dinámico (`DynamicArray`)**: Memoria contigua con índices, visualización de `Size` vs `Capacity`, redimensionamiento automático al llenarse, inserción/borrado por índice o valor y búsqueda lineal.
- **Pila (`Stack` - LIFO)**: Contenedor vertical con indicador dinámico `TOP`, animaciones de `Push`, `Pop`, `Peek` y búsqueda.
- **Cola (`Queue` - FIFO)**: Riel horizontal con indicadores `FRONT` y `REAR`, animaciones de `Enqueue`, `Dequeue` con desplazamiento suave, `Peek` y búsqueda.
- **Lista Simplemente Enlazada (`SingleLinkedList`)**: Flechas direccionales, etiqueta `HEAD`, símbolo eléctrico de **Tierra (`NULL`)** al final, `Push Back`, `Push Front`, `Pop Front`, borrado por valor y búsqueda.
- **Lista Doblemente Enlazada (`DoubleLinkedList`)**: Flechas bidireccionales paralelas (`next`/`prev`), etiquetas `HEAD`/`TAIL` y extremos a `NULL`.
- **Lista Doblemente Enlazada Circular (`CircularDoubleLinkedList`)**: Disposición en anillo **antihorario** con trigonometría (`cos`/`sin`), nodo centinela `CENT` siempre visible (con auto-enlace cuando está vacía) y flechas bidireccionales cerrando el ciclo.

### Algoritmos de Ordenamiento Esenciales
- **Bubble Sort** ($O(n^2)$), **Selection Sort** ($O(n^2)$), **Insertion Sort** ($O(n^2)$), **Merge Sort** ($O(n \log n)$), **Quick Sort** ($O(n \log n)$) y **Heap Sort** ($O(n \log n)$).
- Visualización de barras animadas con métricas en vivo (comparaciones, intercambios/escrituras), modo **Paso +1**, velocidad ajustable (`1..80 pasos/s`), presets (*Aleatorio*, *Invertido*, *Casi Ordenado*) y soporte para comparadores personalizados y archivos externos.

## Características Avanzadas
- **Promoción Automática de Tipos con Templates (`TypedStructureHolder`)**: Cada estructura inicia instanciada como `<int>`, pero al ingresar un decimal o texto (manualmente o desde un archivo) promueve automáticamente a `<double>` o `<std::string>` migrando todos los datos existentes sin perderlos.
- **Comparador Personalizado con Árbol de Expresiones (`ExprComparator.hpp`)**: Parser descendente recursivo que construye y valida un AST de comparación `cmp(a, b)` en tiempo de ejecución (ej. `a < b`, `a > b`, `abs(a) < abs(b)`, `(a % 10) < (b % 10)`, `len(a) < len(b) || (len(a) == len(b) && a < b)`), validando orden estricto débil (`cmp(x, x) == false`).
- **Explorador de Archivos Nativo Multi-Formato (`File_reader.hpp`)**: Abre el diálogo nativo del sistema operativo para seleccionar archivos `.txt`, `.csv`, `.tsv`, `.docx` (Word) o `.pdf`, validando delimitadores (`,`, `;`, espacios, saltos de línea) y detectando automáticamente el tipo de dato.
- **Animaciones Sincronizadas y Seguras**: Cola de operaciones + cola de comandos interna en `DataStructure` (sin punteros colgantes) y `TweenStepCommand` para rotaciones suaves.

## Compilación y Ejecución

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j6
./VisualizadorEstructuras
```
