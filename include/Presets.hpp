/**
 * @file Presets.hpp
 * @brief Didactic and worst-case dataset presets tailored to each data structure.
 */
#pragma once
#include <string>
#include <vector>

/**
 * @brief Named sequence of string tokens illustrating a key case (e.g. worst-case or rotations).
 */
struct DidacticPreset {
    std::string name;
    std::string hint;
    std::vector<std::string> tokens;
};

namespace Presets {

/** @brief Presets illustrating BST worst-case degeneration vs balanced construction. */
inline std::vector<DidacticPreset> bstPresets() {
    return {
        {"Peor Caso: Degenerado O(n)", "Insercion ordenada que degenera el BST en lista.", {"10", "20", "30", "40", "50", "60"}},
        {"Arbol Balanceado (Optimo)", "Orden ideal para arbol simetrico.", {"50", "25", "75", "12", "37", "62", "88"}},
        {"Zig-Zag (Alternado)", "Picos y valles alternados hacia el centro.", {"50", "10", "45", "15", "40", "25"}}
    };
}

/** @brief Presets demonstrating AVL single (LL/RR) and double (LR/RL) rotations. */
inline std::vector<DidacticPreset> avlPresets() {
    return {
        {"Peor Caso: Ascendente (Rot. RR)", "Secuencia creciente que fuerza multiples rotaciones RR.", {"10", "20", "30", "40", "50", "60", "70"}},
        {"Rotaciones Dobles (LR / RL)", "Fuerza rebalanceo complejo LR y RL.", {"30", "10", "20", "50", "40", "45"}},
        {"Secuencia Descendente (Rot. LL)", "Fuerza rotaciones simples hacia la derecha.", {"70", "60", "50", "40", "30", "20", "10"}}
    };
}

/** @brief Presets demonstrating Treap priority rotations during sequential key insertion. */
inline std::vector<DidacticPreset> treapPresets() {
    return {
        {"Claves Ordenadas (Prioridades)", "Muestra como las prioridades aleatorias evitan degenerar.", {"10", "20", "30", "40", "50", "60", "70"}},
        {"Conjunto Mixto (Rotaciones)", "Mezcla de llaves para observar subidas por prioridad.", {"40", "20", "60", "10", "30", "50", "70"}}
    };
}

/** @brief Presets illustrating exponential slot waste vs dense packing in BSTArray. */
inline std::vector<DidacticPreset> bstArrayPresets() {
    return {
        {"Peor Caso: Sesgado (Indices 2i+2)", "Muestra el desperdicio de memoria en arreglos sesgados.", {"10", "20", "30", "40", "50"}},
        {"Arbol Completo (Sin Huecos)", "Llena los indices [0..6] de forma contigua.", {"40", "20", "60", "10", "30", "50", "70"}}
    };
}

/** @brief Presets triggering worst-case sift-up cascades for Min-Heap and Max-Heap. */
inline std::vector<DidacticPreset> heapPresets() {
    return {
        {"Peor Caso Min-Heap (Descendente)", "Cada insercion sube hasta la raiz (O(n log n)).", {"90", "80", "70", "60", "50", "40", "30", "20", "10"}},
        {"Peor Caso Max-Heap (Ascendente)", "Cada nuevo maximo escala hasta el indice [0].", {"10", "20", "30", "40", "50", "60", "70", "80", "90"}},
        {"Ejemplo Mixto", "Arreglo desordenado balanceado.", {"42", "17", "65", "9", "28", "53", "81", "4"}}
    };
}

/** @brief Presets triggering heavy hash collisions and primary clustering for table capacity @p cap. */
inline std::vector<DidacticPreset> hashPresets(size_t cap) {
    size_t m = (cap >= 3) ? cap : 11;
    auto s = [](size_t v) { return std::to_string(v); };
    return {
        {"Auto-Rehash: Crecer (~2x al >=70%)",
         "Inserta 9 claves para superar 70% de carga y duplicar la tabla.",
         {"15", "27", "34", "48", "52", "63", "71", "85", "92"}},
        {"Peor Caso: Colisiones Totales (mod " + s(m) + ")",
         "Todos los elementos caen en el mismo bucket inicial.",
         {s(m), s(2 * m), s(3 * m), s(4 * m), s(5 * m), s(6 * m)}},
        {"Clustering Lineal",
         "Claves consecutivas y multiplos que forman bloques continuos.",
         {"10", s(10 + m), s(10 + 2 * m), "11", s(11 + m), "12"}},
        {"Cadenas de Texto (Rolling Hash)",
         "Auto-promocion a <string> usando hash polinomial.",
         {"gato", "perro", "casa", "arbol", "grafo", "hash", "pila"}}
    };
}

/** @brief Presets for DynamicArray illustrating geometric 2x capacity doubling. */
inline std::vector<DidacticPreset> arrayPresets() {
    return {
        {"Forzar Redimension (4 -> 8 -> 16)", "Inserta 9 elementos disparando dos ampliaciones.", {"10", "20", "30", "40", "50", "60", "70", "80", "90"}},
        {"Muestra Inicial Compacta", "Carga 5 enteros en el arreglo.", {"15", "30", "45", "60", "75"}}
    };
}

/** @brief Presets for LIFO Stack demonstrations. */
inline std::vector<DidacticPreset> stackPresets() {
    return {
        {"Secuencia LIFO (Enteros)", "Apila 5 valores en orden ascendente.", {"10", "20", "30", "40", "50"}},
        {"Pila de Llamadas (Strings)", "Simula frames de ejecucion en una pila.", {"main", "init", "load", "parse", "run"}}
    };
}

/** @brief Presets for FIFO Queue demonstrations. */
inline std::vector<DidacticPreset> queuePresets() {
    return {
        {"Cola FIFO (Turnos)", "Encola 5 elementos desde REAR hacia FRONT.", {"10", "20", "30", "40", "50"}},
        {"Cola de Tareas (Strings)", "Flujo FIFO de trabajos pendientes.", {"job1", "job2", "job3", "job4", "job5"}}
    };
}

/** @brief Presets for singly, doubly, and circular linked lists. */
inline std::vector<DidacticPreset> listPresets() {
    return {
        {"Secuencia Base (6 Nodos)", "Construye una cadena enlazada equilibrada.", {"10", "20", "30", "40", "50", "60"}},
        {"Palabras (Strings)", "Demuestra auto-promocion a nodos de texto.", {"alfa", "beta", "gamma", "delta"}}
    };
}

} // namespace Presets
