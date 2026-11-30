# Visualizador Interactivo de Estructuras de Datos

Herramienta educativa e interactiva escrita en **C++20** que permite visualizar paso a paso el funcionamiento de **10 estructuras de datos** (árboles y estructuras lineales) en tiempo real. Utiliza **SFML 3** para el renderizado gráfico 2D, **ImGui** para la interfaz de control, y una arquitectura modular basada en los patrones **State**, **Command** y un motor de interpolación (**Tweens**).

## Estructuras Soportadas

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

## Características Principales
- **Animaciones Sincronizadas**: Cola de operaciones (`operationQueue`) + cola de comandos (`commandQueue`) + `TweenStepCommand` para que cada inserción, búsqueda, borrado y rotación termine limpiamente antes de iniciar la siguiente.
- **Controles de Reproducción**: Control de velocidad (`0.25x` a `3.0x`), pausa/reanudación, estado en vivo de la operación y botón de centrado de cámara.
- **Lienzo 2D Interactivo**: Cuadrícula de fondo, zoom con la rueda del ratón y paneo con click derecho + arrastrar.
- **Carga Masiva y Pruebas Rápidas**: Botón para insertar 5 valores aleatorios y cargador de archivos `.txt` separados por comas, punto y coma o espacios (incluye `secuencia.txt`).

## Arquitectura del Código
- `include/Visualizer.hpp` & `include/State.hpp`: Máquina de estados finitos (FSM) que desacopla cada estructura en su propio `*State.hpp` dentro de `include/States/`.
- `include/Data_Structure.hpp` & `include/Command.hpp`: Interfaz base polimórfica y comandos (`HighlightNodeCommand`, `FadeInCommand`, `FadeOutCommand`, `ActionCommand`, `TweenStepCommand`).
- `include/VisualNode.hpp` & `src/VisualNode.cpp`: Nodos visuales circulares y rectangulares con interpolación suave (*Lerp/Tween*), opacidad y sub-etiquetas.
- `include/DrawUtils.hpp`, `include/CameraController.hpp`, `include/UIUtils.hpp`, `include/File_reader.hpp`: Utilidades reutilizables de renderizado, cámara, tema oscuro de ImGui y lectura de secuencias.

## Requisitos Técnicos
- **Compilador**: C++20 (GCC 11+, Clang 13+, MSVC 19.30+).
- **CMake**: 3.20 o superior.
- **Dependencias en Linux (Ubuntu/Debian)**:
  ```bash
  sudo apt update && sudo apt install -y libx11-dev libxrandr-dev libxcursor-dev libxi-dev libudev-dev libgl1-mesa-dev libfreetype6-dev
  ```

## Compilación y Ejecución

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j6
./VisualizadorEstructuras
```
