/**
 * @file GraphAlgorithms.hpp
 * @brief Step-recording implementations of 13 classic graph algorithms for animated and Slide playback.
 *
 * Includes BFS, DFS, Kahn's Topological Sort, DFS Topological Sort (reversed post-order),
 * Inverse Topological Sort (direct DFS post-order), Kruskal MST, Prim MST, Dijkstra,
 * Bellman-Ford, SPFA, A* (admissible 2D heuristic), Floyd-Warshall (all-pairs matrix),
 * and DAG Shortest Path.
 */
#pragma once
#include <SFML/System/Vector2.hpp>
#include <vector>
#include <string>
#include <unordered_map>
#include <queue>
#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>
#include <iomanip>

/** @brief Selectable algorithms in the Graph Visualizer. */
enum class GraphAlgo {
    BFS = 0,
    DFS = 1,
    TopoKahn = 2,
    TopoDFS = 3,
    TopoInverse = 4,
    KruskalMST = 5,
    PrimMST = 6,
    Dijkstra = 7,
    BellmanFord = 8,
    SPFA = 9,
    AStar = 10,
    FloydWarshall = 11,
    DAGShortestPath = 12
};

/** @brief Visual role assigned to a vertex in a recorded algorithm step. */
enum class VertexVisState {
    Default = 0,
    Start,
    Target,
    InFrontier,
    Current,
    Visited,
    OnPath,
    CycleError
};

/** @brief Visual role assigned to an edge in a recorded algorithm step. */
enum class EdgeVisState {
    Default = 0,
    Dimmed,
    Exploring,
    Relaxed,
    Accepted,
    Rejected,
    FinalPath
};

/** @brief Immutable snapshot of a vertex passed to the algorithm engine. */
struct AlgoVertexInput {
    int id = 0;
    std::string label;
    sf::Vector2f pos{0.f, 0.f};
};

/** @brief Immutable snapshot of an edge passed to the algorithm engine. */
struct AlgoEdgeInput {
    int fromId = 0;
    int toId = 0;
    int weight = 1;
};

/** @brief Complete immutable graph snapshot evaluated by GraphAlgorithms::run(). */
struct AlgoGraphInput {
    std::vector<AlgoVertexInput> vertices;
    std::vector<AlgoEdgeInput> edges;
    bool directed = false;
    bool weighted = true;
};

/** @brief Single recorded visual frame emitted by a graph algorithm. */
struct GraphStep {
    std::unordered_map<int, VertexVisState> vertexStates;
    std::unordered_map<int, std::string> vertexBadges;
    std::vector<EdgeVisState> edgeStates;
    std::string caption;
    std::string auxStructure;
    std::string metrics;
    std::vector<std::vector<std::string>> floydMatrix;
    std::vector<std::string> floydLabels;
    int floydPivotK = -1;
};

/** @brief Output of executing an algorithm: validation flag, error message, and step timeline. */
struct GraphAlgoResult {
    bool valid = true;
    std::string errorMessage;
    std::vector<GraphStep> steps;
    std::string summary;
};

namespace GraphAlgorithms {

inline constexpr int MAX_STEPS = 1200;

inline const char* algoDisplayName(GraphAlgo a) {
    switch (a) {
        case GraphAlgo::BFS:             return "BFS (Anchura)  O(V + E)";
        case GraphAlgo::DFS:             return "DFS (Profundidad)  O(V + E)";
        case GraphAlgo::TopoKahn:        return "Topologico: Kahn (Grados)  O(V + E)";
        case GraphAlgo::TopoDFS:         return "Topologico: DFS Postorden Inv.  O(V + E)";
        case GraphAlgo::TopoInverse:     return "Topologico Inverso (Postorden)  O(V + E)";
        case GraphAlgo::KruskalMST:      return "MST: Kruskal (Union-Find)  O(E log E)";
        case GraphAlgo::PrimMST:         return "MST: Prim (Desde Origen)  O(E log V)";
        case GraphAlgo::Dijkstra:        return "Camino Minimo: Dijkstra  O((V+E) log V)";
        case GraphAlgo::BellmanFord:     return "Camino Minimo: Bellman-Ford  O(V * E)";
        case GraphAlgo::SPFA:            return "Camino Minimo: SPFA (Cola)  O(V * E)";
        case GraphAlgo::AStar:           return "Camino Minimo: A* (Heuristica 2D)";
        case GraphAlgo::FloydWarshall:   return "Todos los Pares: Floyd-Warshall  O(V^3)";
        case GraphAlgo::DAGShortestPath: return "Camino Minimo en DAG  O(V + E)";
    }
    return "BFS (Anchura)";
}

inline bool algoUsesStart(GraphAlgo a) {
    return a != GraphAlgo::TopoKahn && a != GraphAlgo::TopoDFS &&
           a != GraphAlgo::TopoInverse && a != GraphAlgo::KruskalMST;
}

inline bool algoUsesTarget(GraphAlgo a) {
    return a == GraphAlgo::Dijkstra || a == GraphAlgo::BellmanFord ||
           a == GraphAlgo::SPFA || a == GraphAlgo::AStar ||
           a == GraphAlgo::FloydWarshall || a == GraphAlgo::DAGShortestPath;
}

namespace detail {

struct AdjNeighbor {
    int to = -1;
    int weight = 1;
    int edgeIdx = -1;
};

struct GraphContext {
    const AlgoGraphInput& in;
    int n = 0;
    int m = 0;
    std::unordered_map<int, int> idToIdx;
    std::vector<std::vector<AdjNeighbor>> adj;

    explicit GraphContext(const AlgoGraphInput& input)
        : in(input), n(static_cast<int>(input.vertices.size())), m(static_cast<int>(input.edges.size())), adj(n) {
        for (int i = 0; i < n; ++i) {
            idToIdx[input.vertices[static_cast<size_t>(i)].id] = i;
        }
        for (int ei = 0; ei < m; ++ei) {
            const auto& e = input.edges[static_cast<size_t>(ei)];
            auto itU = idToIdx.find(e.fromId);
            auto itV = idToIdx.find(e.toId);
            if (itU == idToIdx.end() || itV == idToIdx.end()) continue;
            int u = itU->second;
            int v = itV->second;
            int w = input.weighted ? e.weight : 1;
            adj[u].push_back({v, w, ei});
            if (!input.directed && u != v) {
                adj[v].push_back({u, w, ei});
            }
        }
    }

    int idxOf(int id) const {
        auto it = idToIdx.find(id);
        return (it != idToIdx.end()) ? it->second : 0;
    }

    std::string lbl(int idx) const {
        return in.vertices[static_cast<size_t>(idx)].label;
    }

    int vid(int idx) const {
        return in.vertices[static_cast<size_t>(idx)].id;
    }

    int edgeWeight(int ei) const {
        return in.weighted ? in.edges[static_cast<size_t>(ei)].weight : 1;
    }

    GraphStep makeBaseStep(VertexVisState defaultV = VertexVisState::Default,
                           EdgeVisState defaultE = EdgeVisState::Default) const {
        GraphStep s;
        for (const auto& v : in.vertices) {
            s.vertexStates[v.id] = defaultV;
        }
        s.edgeStates.assign(static_cast<size_t>(m), defaultE);
        return s;
    }
};

inline void pushStep(GraphAlgoResult& res, GraphStep step) {
    if (static_cast<int>(res.steps.size()) < MAX_STEPS) {
        res.steps.push_back(std::move(step));
    }
}

inline std::string joinLabels(const GraphContext& g, const std::vector<int>& order, const char* sep = " -> ") {
    if (order.empty()) return "[]";
    std::string out = "[";
    for (size_t i = 0; i < order.size(); ++i) {
        if (i > 0) out += sep;
        out += g.lbl(order[i]);
    }
    out += "]";
    return out;
}

inline std::string fmtNum(double v) {
    std::ostringstream oss;
    if (std::abs(v - std::round(v)) < 1e-4) {
        oss << static_cast<long long>(std::llround(v));
    } else {
        oss << std::fixed << std::setprecision(1) << v;
    }
    return oss.str();
}

inline void resetTransientEdges(std::vector<EdgeVisState>& edges) {
    for (auto& es : edges) {
        if (es == EdgeVisState::Exploring || es == EdgeVisState::Relaxed) {
            es = EdgeVisState::Default;
        }
    }
}

// -----------------------------------------------------------------------------
// 1. BFS
// -----------------------------------------------------------------------------
inline GraphAlgoResult runBFS(const GraphContext& g, int startId) {
    GraphAlgoResult res;
    int sIdx = g.idxOf(startId);
    std::vector<bool> vis(g.n, false);
    std::vector<int> dist(g.n, -1);
    std::vector<int> order;
    std::queue<int> q;

    GraphStep step = g.makeBaseStep();
    vis[sIdx] = true;
    dist[sIdx] = 0;
    q.push(sIdx);
    step.vertexStates[g.vid(sIdx)] = VertexVisState::InFrontier;
    step.vertexBadges[g.vid(sIdx)] = "d=0";
    step.auxStructure = "Cola BFS: [" + g.lbl(sIdx) + "]";
    step.metrics = "Visitados: 0/" + std::to_string(g.n);
    step.caption = "Inicio BFS desde " + g.lbl(sIdx) + " (distancia 0).";
    pushStep(res, step);

    auto queueStr = [&](std::queue<int> copy) {
        std::vector<int> items;
        while (!copy.empty()) { items.push_back(copy.front()); copy.pop(); }
        return joinLabels(g, items, ", ");
    };

    while (!q.empty()) {
        int u = q.front();
        q.pop();
        order.push_back(u);

        resetTransientEdges(step.edgeStates);
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.auxStructure = "Cola BFS: " + queueStr(q) + "  |  Orden: " + joinLabels(g, order);
        step.metrics = "Visitados: " + std::to_string(order.size()) + "/" + std::to_string(g.n);
        step.caption = "Extrayendo " + g.lbl(u) + " (d=" + std::to_string(dist[u]) + ") de la cola.";
        pushStep(res, step);

        for (const auto& nb : g.adj[u]) {
            if (!vis[nb.to]) {
                vis[nb.to] = true;
                dist[nb.to] = dist[u] + 1;
                q.push(nb.to);
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Accepted;
                step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                step.vertexBadges[g.vid(nb.to)] = "d=" + std::to_string(dist[nb.to]);
                step.auxStructure = "Cola BFS: " + queueStr(q) + "  |  Orden: " + joinLabels(g, order);
                step.caption = "Descubre " + g.lbl(nb.to) + " desde " + g.lbl(u) + " -> encolado con d=" + std::to_string(dist[nb.to]) + ".";
                pushStep(res, step);
            } else if (step.edgeStates[static_cast<size_t>(nb.edgeIdx)] == EdgeVisState::Default) {
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Exploring;
                step.caption = "Arista hacia " + g.lbl(nb.to) + " ignorada (ya visitado).";
                pushStep(res, step);
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Dimmed;
            }
        }
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
    }

    resetTransientEdges(step.edgeStates);
    for (size_t ei = 0; ei < step.edgeStates.size(); ++ei) {
        if (step.edgeStates[ei] == EdgeVisState::Default) step.edgeStates[ei] = EdgeVisState::Dimmed;
    }
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.auxStructure = "Orden BFS: " + joinLabels(g, order);
    step.metrics = "Alcanzados: " + std::to_string(order.size()) + "/" + std::to_string(g.n);
    step.caption = "BFS finalizado desde " + g.lbl(sIdx) + ": " + joinLabels(g, order);
    pushStep(res, step);
    res.summary = step.caption;
    return res;
}

// -----------------------------------------------------------------------------
// 2. DFS
// -----------------------------------------------------------------------------
inline GraphAlgoResult runDFS(const GraphContext& g, int startId) {
    GraphAlgoResult res;
    int sIdx = g.idxOf(startId);
    std::vector<int> state(g.n, 0); // 0=unvisited, 1=visiting, 2=done
    std::vector<int> disc(g.n, 0), fin(g.n, 0);
    std::vector<int> stackVec, order;
    int timer = 0;

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.auxStructure = "Pila DFS: []";
    step.metrics = "Visitados: 0/" + std::to_string(g.n);
    step.caption = "Inicio DFS desde " + g.lbl(sIdx) + ".";
    pushStep(res, step);

    auto dfs = [&](auto& self, int u) -> void {
        state[u] = 1;
        disc[u] = ++timer;
        stackVec.push_back(u);
        order.push_back(u);

        resetTransientEdges(step.edgeStates);
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.vertexBadges[g.vid(u)] = std::to_string(disc[u]) + "/?";
        step.auxStructure = "Pila DFS: " + joinLabels(g, stackVec, ", ") + "  |  Orden: " + joinLabels(g, order);
        step.metrics = "Descubiertos: " + std::to_string(order.size()) + "/" + std::to_string(g.n);
        step.caption = "Entrando a " + g.lbl(u) + " (t_desc=" + std::to_string(disc[u]) + ").";
        pushStep(res, step);

        for (const auto& nb : g.adj[u]) {
            if (state[nb.to] == 0) {
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Accepted;
                step.vertexStates[g.vid(u)] = VertexVisState::InFrontier;
                step.caption = "Avanzando por arista de arbol " + g.lbl(u) + " -> " + g.lbl(nb.to) + ".";
                pushStep(res, step);
                self(self, nb.to);
                step.vertexStates[g.vid(u)] = VertexVisState::Current;
                step.auxStructure = "Pila DFS: " + joinLabels(g, stackVec, ", ") + "  |  Orden: " + joinLabels(g, order);
                step.caption = "Regreso (backtrack) a " + g.lbl(u) + ".";
                pushStep(res, step);
            } else if (step.edgeStates[static_cast<size_t>(nb.edgeIdx)] == EdgeVisState::Default) {
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Exploring;
                step.caption = "Arista hacia " + g.lbl(nb.to) + (state[nb.to] == 1 ? " (retroceso / ciclo)." : " (ya cerrado).");
                pushStep(res, step);
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Dimmed;
            }
        }

        state[u] = 2;
        fin[u] = ++timer;
        if (!stackVec.empty()) stackVec.pop_back();
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
        step.vertexBadges[g.vid(u)] = std::to_string(disc[u]) + "/" + std::to_string(fin[u]);
        step.auxStructure = "Pila DFS: " + joinLabels(g, stackVec, ", ") + "  |  Orden: " + joinLabels(g, order);
        step.caption = "Cerrando " + g.lbl(u) + " (t=" + std::to_string(disc[u]) + "/" + std::to_string(fin[u]) + ").";
        pushStep(res, step);
    };

    dfs(dfs, sIdx);

    resetTransientEdges(step.edgeStates);
    for (auto& es : step.edgeStates) {
        if (es == EdgeVisState::Default) es = EdgeVisState::Dimmed;
    }
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.auxStructure = "Orden DFS: " + joinLabels(g, order);
    step.metrics = "Alcanzados: " + std::to_string(order.size()) + "/" + std::to_string(g.n);
    step.caption = "DFS finalizado desde " + g.lbl(sIdx) + ": " + joinLabels(g, order);
    pushStep(res, step);
    res.summary = step.caption;
    return res;
}

// -----------------------------------------------------------------------------
// 3. Topological Sort - Kahn
// -----------------------------------------------------------------------------
inline GraphAlgoResult runTopoKahn(const GraphContext& g) {
    GraphAlgoResult res;
    if (!g.in.directed) {
        res.valid = false;
        res.errorMessage = "El ordenamiento topologico requiere un Grafo Dirigido (activa 'Grafo Dirigido').";
        return res;
    }

    std::vector<int> indeg(g.n, 0);
    for (int u = 0; u < g.n; ++u) {
        for (const auto& nb : g.adj[u]) indeg[nb.to]++;
    }

    std::queue<int> q;
    GraphStep step = g.makeBaseStep();
    for (int i = 0; i < g.n; ++i) {
        step.vertexBadges[g.vid(i)] = "in=" + std::to_string(indeg[i]);
        if (indeg[i] == 0) {
            q.push(i);
            step.vertexStates[g.vid(i)] = VertexVisState::InFrontier;
        }
    }

    auto qStr = [&](std::queue<int> copy) {
        std::vector<int> items;
        while (!copy.empty()) { items.push_back(copy.front()); copy.pop(); }
        return joinLabels(g, items, ", ");
    };

    step.auxStructure = "Cola grado 0: " + qStr(q);
    step.metrics = "Procesados: 0/" + std::to_string(g.n);
    step.caption = "Kahn: nodos con grado de entrada 0 encolados inicialmente.";
    pushStep(res, step);

    std::vector<int> order;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        order.push_back(u);

        resetTransientEdges(step.edgeStates);
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.vertexBadges[g.vid(u)] = "#" + std::to_string(order.size());
        step.auxStructure = "Orden Topologico: " + joinLabels(g, order) + "  |  Cola: " + qStr(q);
        step.metrics = "Procesados: " + std::to_string(order.size()) + "/" + std::to_string(g.n);
        step.caption = "Emitiendo " + g.lbl(u) + " como #" + std::to_string(order.size()) + " y reduciendo grados de vecinos.";
        pushStep(res, step);

        for (const auto& nb : g.adj[u]) {
            indeg[nb.to]--;
            step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Accepted;
            step.vertexBadges[g.vid(nb.to)] = "in=" + std::to_string(indeg[nb.to]);
            if (indeg[nb.to] == 0) {
                q.push(nb.to);
                step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                step.caption = "Grado de entrada de " + g.lbl(nb.to) + " bajo a 0 -> encolado.";
            } else {
                step.caption = "Grado de entrada de " + g.lbl(nb.to) + " reducido a " + std::to_string(indeg[nb.to]) + ".";
            }
            step.auxStructure = "Orden Topologico: " + joinLabels(g, order) + "  |  Cola: " + qStr(q);
            pushStep(res, step);
        }
        step.vertexStates[g.vid(u)] = VertexVisState::OnPath;
    }

    if (static_cast<int>(order.size()) < g.n) {
        for (int i = 0; i < g.n; ++i) {
            if (indeg[i] > 0) step.vertexStates[g.vid(i)] = VertexVisState::CycleError;
        }
        step.caption = "CICLO DETECTADO: Kahn solo ordeno " + std::to_string(order.size()) + "/" + std::to_string(g.n) + " nodos. No es un DAG.";
        res.summary = step.caption;
        pushStep(res, step);
        return res;
    }

    step.auxStructure = "Orden Topologico (Kahn): " + joinLabels(g, order);
    step.caption = "Orden Topologico completo (Kahn): " + joinLabels(g, order);
    res.summary = step.caption;
    pushStep(res, step);
    return res;
}

// -----------------------------------------------------------------------------
// 4 & 5. Topological Sort via DFS Post-Order (Normal & Inverse)
// -----------------------------------------------------------------------------
inline GraphAlgoResult runTopoPostOrderDFS(const GraphContext& g, bool inverseResult) {
    GraphAlgoResult res;
    if (!g.in.directed) {
        res.valid = false;
        res.errorMessage = "El ordenamiento topologico requiere un Grafo Dirigido (activa 'Grafo Dirigido').";
        return res;
    }

    std::vector<int> color(g.n, 0); // 0=unvisited, 1=visiting, 2=finished
    std::vector<int> postOrder;
    bool hasCycle = false;

    GraphStep step = g.makeBaseStep();
    step.auxStructure = "Postorden DFS: []";
    step.metrics = "Completados: 0/" + std::to_string(g.n);
    step.caption = inverseResult
        ? "Orden Topologico Inverso: ejecutando DFS y registrando postorden directo."
        : "Orden Topologico DFS: ejecutando DFS para luego invertir el postorden.";
    pushStep(res, step);

    auto dfs = [&](auto& self, int u) -> void {
        if (hasCycle) return;
        color[u] = 1;
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.caption = "Visitando " + g.lbl(u) + " (en recursion).";
        pushStep(res, step);

        for (const auto& nb : g.adj[u]) {
            if (hasCycle) return;
            if (color[nb.to] == 0) {
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Accepted;
                step.vertexStates[g.vid(u)] = VertexVisState::InFrontier;
                self(self, nb.to);
                if (hasCycle) return;
                step.vertexStates[g.vid(u)] = VertexVisState::Current;
            } else if (color[nb.to] == 1) {
                hasCycle = true;
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Rejected;
                step.vertexStates[g.vid(u)] = VertexVisState::CycleError;
                step.vertexStates[g.vid(nb.to)] = VertexVisState::CycleError;
                step.caption = "CICLO DETECTADO por arista de retroceso " + g.lbl(u) + " -> " + g.lbl(nb.to) + "!";
                pushStep(res, step);
                return;
            } else {
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Dimmed;
            }
        }

        color[u] = 2;
        postOrder.push_back(u);
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
        step.vertexBadges[g.vid(u)] = "post#" + std::to_string(postOrder.size());
        step.auxStructure = "Postorden: " + joinLabels(g, postOrder);
        step.metrics = "Completados: " + std::to_string(postOrder.size()) + "/" + std::to_string(g.n);
        step.caption = "Finalizo " + g.lbl(u) + " -> agregado al postorden (#" + std::to_string(postOrder.size()) + ").";
        pushStep(res, step);
    };

    for (int i = 0; i < g.n && !hasCycle; ++i) {
        if (color[i] == 0) dfs(dfs, i);
    }

    if (hasCycle) {
        res.summary = step.caption;
        return res;
    }

    std::vector<int> finalOrder = postOrder;
    if (!inverseResult) {
        std::reverse(finalOrder.begin(), finalOrder.end());
    }

    for (size_t i = 0; i < finalOrder.size(); ++i) {
        int idx = finalOrder[i];
        step.vertexStates[g.vid(idx)] = VertexVisState::OnPath;
        step.vertexBadges[g.vid(idx)] = (inverseResult ? "inv#" : "#") + std::to_string(i + 1);
    }
    step.auxStructure = (inverseResult ? "Topologico Inverso: " : "Topologico (Postorden Inv.): ") + joinLabels(g, finalOrder);
    step.caption = inverseResult
        ? ("Orden Topologico Inverso (postorden directo, sumideros primero): " + joinLabels(g, finalOrder))
        : ("Orden Topologico (postorden invertido, fuentes primero): " + joinLabels(g, finalOrder));
    res.summary = step.caption;
    pushStep(res, step);
    return res;
}

// -----------------------------------------------------------------------------
// 6. Kruskal MST
// -----------------------------------------------------------------------------
inline GraphAlgoResult runKruskalMST(const GraphContext& g) {
    GraphAlgoResult res;
    if (g.n == 0) return res;

    struct KEdge { int u, v, w, ei; };
    std::vector<KEdge> sortedEdges;
    for (int ei = 0; ei < g.m; ++ei) {
        const auto& e = g.in.edges[static_cast<size_t>(ei)];
        int u = g.idxOf(e.fromId);
        int v = g.idxOf(e.toId);
        if (u != v) sortedEdges.push_back({u, v, g.edgeWeight(ei), ei});
    }
    std::sort(sortedEdges.begin(), sortedEdges.end(), [](const KEdge& a, const KEdge& b) {
        return a.w < b.w;
    });

    std::vector<int> parent(g.n), rank(g.n, 0);
    for (int i = 0; i < g.n; ++i) parent[i] = i;
    auto findRoot = [&](auto& self, int x) -> int {
        return parent[x] == x ? x : (parent[x] = self(self, parent[x]));
    };

    GraphStep step = g.makeBaseStep();
    step.auxStructure = "Aristas ordenadas por peso: " + std::to_string(sortedEdges.size());
    step.metrics = "Peso MST: 0  |  Aristas: 0/" + std::to_string(std::max(0, g.n - 1));
    step.caption = g.in.directed
        ? "Kruskal (tratando aristas como no dirigidas): ordenando aristas por menor peso."
        : "Kruskal: ordenando todas las aristas de menor a mayor peso.";
    pushStep(res, step);

    long long totalWeight = 0;
    int mstEdges = 0;
    std::vector<int> acceptedEdges;

    for (const auto& ke : sortedEdges) {
        step.edgeStates[static_cast<size_t>(ke.ei)] = EdgeVisState::Exploring;
        step.vertexStates[g.vid(ke.u)] = VertexVisState::Current;
        step.vertexStates[g.vid(ke.v)] = VertexVisState::Current;
        step.caption = "Evaluando arista " + g.lbl(ke.u) + " - " + g.lbl(ke.v) + " (peso " + std::to_string(ke.w) + ")...";
        pushStep(res, step);

        int ru = findRoot(findRoot, ke.u);
        int rv = findRoot(findRoot, ke.v);
        if (ru != rv) {
            if (rank[ru] < rank[rv]) std::swap(ru, rv);
            parent[rv] = ru;
            if (rank[ru] == rank[rv]) rank[ru]++;

            totalWeight += ke.w;
            mstEdges++;
            acceptedEdges.push_back(ke.ei);
            step.edgeStates[static_cast<size_t>(ke.ei)] = EdgeVisState::Accepted;
            step.vertexStates[g.vid(ke.u)] = VertexVisState::Visited;
            step.vertexStates[g.vid(ke.v)] = VertexVisState::Visited;
            step.metrics = "Peso MST: " + std::to_string(totalWeight) + "  |  Aristas: " + std::to_string(mstEdges) + "/" + std::to_string(std::max(0, g.n - 1));
            step.caption = "ACEPTADA " + g.lbl(ke.u) + "-" + g.lbl(ke.v) + " (peso " + std::to_string(ke.w) + "). Une componentes.";
            pushStep(res, step);
        } else {
            step.edgeStates[static_cast<size_t>(ke.ei)] = EdgeVisState::Rejected;
            step.vertexStates[g.vid(ke.u)] = VertexVisState::Visited;
            step.vertexStates[g.vid(ke.v)] = VertexVisState::Visited;
            step.caption = "RECHAZADA " + g.lbl(ke.u) + "-" + g.lbl(ke.v) + " (formaria ciclo en Union-Find).";
            pushStep(res, step);
            step.edgeStates[static_cast<size_t>(ke.ei)] = EdgeVisState::Dimmed;
        }
    }

    for (auto& es : step.edgeStates) es = EdgeVisState::Dimmed;
    for (int ei : acceptedEdges) step.edgeStates[static_cast<size_t>(ei)] = EdgeVisState::FinalPath;
    for (int i = 0; i < g.n; ++i) step.vertexStates[g.vid(i)] = VertexVisState::OnPath;

    step.caption = "Kruskal finalizado! Peso total MST = " + std::to_string(totalWeight) +
                   (mstEdges < g.n - 1 ? " (Bosque de recubrimiento: grafo desconexo)" : "");
    res.summary = step.caption;
    pushStep(res, step);
    return res;
}

// -----------------------------------------------------------------------------
// 7. Prim MST
// -----------------------------------------------------------------------------
inline GraphAlgoResult runPrimMST(const GraphContext& g, int startId) {
    GraphAlgoResult res;
    int sIdx = g.idxOf(startId);
    constexpr int INF = std::numeric_limits<int>::max() / 4;

    // Build symmetric adjacency even if directed flag is toggled on.
    std::vector<std::vector<AdjNeighbor>> undirAdj(g.n);
    for (int ei = 0; ei < g.m; ++ei) {
        const auto& e = g.in.edges[static_cast<size_t>(ei)];
        int u = g.idxOf(e.fromId);
        int v = g.idxOf(e.toId);
        if (u == v) continue;
        int w = g.edgeWeight(ei);
        undirAdj[u].push_back({v, w, ei});
        undirAdj[v].push_back({u, w, ei});
    }

    std::vector<int> key(g.n, INF), parentEdge(g.n, -1);
    std::vector<bool> inMST(g.n, false);
    key[sIdx] = 0;

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexBadges[g.vid(sIdx)] = "k=0";
    step.metrics = "Peso MST: 0  |  Nodos: 0/" + std::to_string(g.n);
    step.caption = (g.in.directed ? "Prim (modo no dirigido) desde " : "Prim MST desde ") + g.lbl(sIdx) + ".";
    pushStep(res, step);

    long long totalWeight = 0;
    int count = 0;
    std::vector<int> acceptedEdges;

    for (int iter = 0; iter < g.n; ++iter) {
        int u = -1;
        for (int i = 0; i < g.n; ++i) {
            if (!inMST[i] && key[i] < INF && (u < 0 || key[i] < key[u])) {
                u = i;
            }
        }
        if (u < 0) break;

        inMST[u] = true;
        count++;
        totalWeight += key[u];
        if (parentEdge[u] >= 0) {
            step.edgeStates[static_cast<size_t>(parentEdge[u])] = EdgeVisState::Accepted;
            acceptedEdges.push_back(parentEdge[u]);
        }

        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.metrics = "Peso MST: " + std::to_string(totalWeight) + "  |  Nodos: " + std::to_string(count) + "/" + std::to_string(g.n);
        step.caption = "Agregando " + g.lbl(u) + " al MST (costo arista = " + std::to_string(key[u]) + ").";
        pushStep(res, step);

        for (const auto& nb : undirAdj[u]) {
            if (!inMST[nb.to] && nb.weight < key[nb.to]) {
                key[nb.to] = nb.weight;
                parentEdge[nb.to] = nb.edgeIdx;
                step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                step.vertexBadges[g.vid(nb.to)] = "k=" + std::to_string(nb.weight);
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Relaxed;
                step.caption = "Frontera actualizada: " + g.lbl(nb.to) + " con llave k=" + std::to_string(nb.weight) + ".";
                pushStep(res, step);
                if (step.edgeStates[static_cast<size_t>(nb.edgeIdx)] == EdgeVisState::Relaxed) {
                    step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Default;
                }
            }
        }
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
    }

    for (auto& es : step.edgeStates) es = EdgeVisState::Dimmed;
    for (int ei : acceptedEdges) step.edgeStates[static_cast<size_t>(ei)] = EdgeVisState::FinalPath;
    for (int i = 0; i < g.n; ++i) {
        if (inMST[i]) step.vertexStates[g.vid(i)] = VertexVisState::OnPath;
    }
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.caption = "Prim finalizado! Peso total MST = " + std::to_string(totalWeight) +
                   (count < g.n ? " (Componente alcanzable)" : "");
    res.summary = step.caption;
    pushStep(res, step);
    return res;
}

// -----------------------------------------------------------------------------
// Shortest-Path Highlight Helper
// -----------------------------------------------------------------------------
inline void emitPathResultStep(GraphAlgoResult& res, GraphStep& step, const GraphContext& g,
                               int sIdx, int tIdx, const std::vector<long long>& dist,
                               const std::vector<int>& parentEdge, const std::vector<int>& parentNode,
                               const std::string& algoLabel) {
    constexpr long long INF = std::numeric_limits<long long>::max() / 4;
    resetTransientEdges(step.edgeStates);

    if (dist[tIdx] >= INF) {
        step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
        step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
        step.caption = algoLabel + ": " + g.lbl(tIdx) + " es inalcanzable desde " + g.lbl(sIdx) + ".";
        res.summary = step.caption;
        pushStep(res, step);
        return;
    }

    for (auto& es : step.edgeStates) es = EdgeVisState::Dimmed;
    std::vector<int> path;
    int cur = tIdx;
    int guard = 0;
    while (cur >= 0 && guard <= g.n) {
        path.push_back(cur);
        step.vertexStates[g.vid(cur)] = VertexVisState::OnPath;
        if (parentEdge[cur] >= 0) {
            step.edgeStates[static_cast<size_t>(parentEdge[cur])] = EdgeVisState::FinalPath;
        }
        if (cur == sIdx) break;
        cur = parentNode[cur];
        guard++;
    }
    std::reverse(path.begin(), path.end());
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.auxStructure = "Ruta optima: " + joinLabels(g, path);
    step.metrics = "Distancia total: " + std::to_string(dist[tIdx]);
    step.caption = algoLabel + " completado! Camino minimo " + g.lbl(sIdx) + " -> " + g.lbl(tIdx) +
                   " = " + std::to_string(dist[tIdx]) + " (" + joinLabels(g, path) + ")";
    res.summary = step.caption;
    pushStep(res, step);
}

// -----------------------------------------------------------------------------
// 8. Dijkstra
// -----------------------------------------------------------------------------
inline GraphAlgoResult runDijkstra(const GraphContext& g, int startId, int targetId) {
    GraphAlgoResult res;
    for (int ei = 0; ei < g.m; ++ei) {
        if (g.edgeWeight(ei) < 0) {
            res.valid = false;
            res.errorMessage = "Dijkstra no admite pesos negativos. Usa Bellman-Ford, SPFA o Floyd-Warshall.";
            return res;
        }
    }

    int sIdx = g.idxOf(startId);
    int tIdx = g.idxOf(targetId);
    constexpr long long INF = std::numeric_limits<long long>::max() / 4;

    std::vector<long long> dist(g.n, INF);
    std::vector<int> parentNode(g.n, -1), parentEdge(g.n, -1);
    std::vector<bool> settled(g.n, false);

    using PQItem = std::pair<long long, int>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> pq;

    dist[sIdx] = 0;
    pq.push({0, sIdx});

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.vertexBadges[g.vid(sIdx)] = "d=0";
    step.caption = "Dijkstra: origen " + g.lbl(sIdx) + " -> destino " + g.lbl(tIdx) + ".";
    pushStep(res, step);

    size_t relaxations = 0;
    while (!pq.empty()) {
        auto [du, u] = pq.top();
        pq.pop();
        if (settled[u]) continue;
        settled[u] = true;

        resetTransientEdges(step.edgeStates);
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.metrics = "Relajaciones: " + std::to_string(relaxations);
        step.caption = "Fijando vertice " + g.lbl(u) + " con distancia minima d=" + std::to_string(du) + ".";
        pushStep(res, step);

        if (u == tIdx) break;

        for (const auto& nb : g.adj[u]) {
            if (settled[nb.to]) continue;
            long long nd = du + nb.weight;
            step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Exploring;
            if (nd < dist[nb.to]) {
                dist[nb.to] = nd;
                parentNode[nb.to] = u;
                parentEdge[nb.to] = nb.edgeIdx;
                pq.push({nd, nb.to});
                relaxations++;
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Relaxed;
                step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                step.vertexBadges[g.vid(nb.to)] = "d=" + std::to_string(nd);
                step.metrics = "Relajaciones: " + std::to_string(relaxations);
                step.caption = "Relajada " + g.lbl(u) + " -> " + g.lbl(nb.to) + ": nueva d=" + std::to_string(nd) + ".";
                pushStep(res, step);
            }
        }
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
    }

    emitPathResultStep(res, step, g, sIdx, tIdx, dist, parentEdge, parentNode, "Dijkstra");
    return res;
}

// -----------------------------------------------------------------------------
// 9. Bellman-Ford
// -----------------------------------------------------------------------------
inline GraphAlgoResult runBellmanFord(const GraphContext& g, int startId, int targetId) {
    GraphAlgoResult res;
    int sIdx = g.idxOf(startId);
    int tIdx = g.idxOf(targetId);
    constexpr long long INF = std::numeric_limits<long long>::max() / 4;

    struct DirEdge { int u, v, w, ei; };
    std::vector<DirEdge> dirEdges;
    for (int u = 0; u < g.n; ++u) {
        for (const auto& nb : g.adj[u]) {
            dirEdges.push_back({u, nb.to, nb.weight, nb.edgeIdx});
        }
    }

    std::vector<long long> dist(g.n, INF);
    std::vector<int> parentNode(g.n, -1), parentEdge(g.n, -1);
    dist[sIdx] = 0;

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.vertexBadges[g.vid(sIdx)] = "d=0";
    step.caption = "Bellman-Ford: hasta V-1 (" + std::to_string(std::max(0, g.n - 1)) + ") pasadas sobre todas las aristas.";
    pushStep(res, step);

    size_t relaxCount = 0;
    for (int pass = 1; pass <= g.n - 1; ++pass) {
        bool anyChange = false;
        resetTransientEdges(step.edgeStates);
        step.auxStructure = "Pasada " + std::to_string(pass) + " / " + std::to_string(g.n - 1);
        step.caption = "Bellman-Ford: iniciando pasada #" + std::to_string(pass) + ".";
        pushStep(res, step);

        for (const auto& de : dirEdges) {
            if (dist[de.u] >= INF) continue;
            long long nd = dist[de.u] + de.w;
            if (nd < dist[de.v]) {
                dist[de.v] = nd;
                parentNode[de.v] = de.u;
                parentEdge[de.v] = de.ei;
                anyChange = true;
                relaxCount++;
                step.edgeStates[static_cast<size_t>(de.ei)] = EdgeVisState::Relaxed;
                step.vertexStates[g.vid(de.v)] = VertexVisState::InFrontier;
                step.vertexBadges[g.vid(de.v)] = "d=" + std::to_string(nd);
                step.metrics = "Relajaciones: " + std::to_string(relaxCount);
                step.caption = "Pasada " + std::to_string(pass) + ": " + g.lbl(de.u) + " -> " + g.lbl(de.v) + " relaja d=" + std::to_string(nd) + ".";
                pushStep(res, step);
            }
        }
        if (!anyChange) {
            step.caption = "Pasada " + std::to_string(pass) + " sin cambios -> convergencia temprana.";
            pushStep(res, step);
            break;
        }
    }

    // N-th pass: detect negative-weight cycle reachable from start.
    for (const auto& de : dirEdges) {
        if (dist[de.u] < INF && dist[de.u] + de.w < dist[de.v]) {
            step.edgeStates[static_cast<size_t>(de.ei)] = EdgeVisState::Rejected;
            step.vertexStates[g.vid(de.u)] = VertexVisState::CycleError;
            step.vertexStates[g.vid(de.v)] = VertexVisState::CycleError;
            step.caption = "CICLO NEGATIVO DETECTADO en arista " + g.lbl(de.u) + " -> " + g.lbl(de.v) + "! No existe camino minimo finito.";
            res.summary = step.caption;
            pushStep(res, step);
            return res;
        }
    }

    emitPathResultStep(res, step, g, sIdx, tIdx, dist, parentEdge, parentNode, "Bellman-Ford");
    return res;
}

// -----------------------------------------------------------------------------
// 10. SPFA (Shortest Path Faster Algorithm)
// -----------------------------------------------------------------------------
inline GraphAlgoResult runSPFA(const GraphContext& g, int startId, int targetId) {
    GraphAlgoResult res;
    int sIdx = g.idxOf(startId);
    int tIdx = g.idxOf(targetId);
    constexpr long long INF = std::numeric_limits<long long>::max() / 4;

    std::vector<long long> dist(g.n, INF);
    std::vector<int> parentNode(g.n, -1), parentEdge(g.n, -1), enqCount(g.n, 0);
    std::vector<bool> inQueue(g.n, false);
    std::queue<int> q;

    dist[sIdx] = 0;
    q.push(sIdx);
    inQueue[sIdx] = true;
    enqCount[sIdx] = 1;

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.vertexBadges[g.vid(sIdx)] = "d=0";
    step.auxStructure = "Cola SPFA: [" + g.lbl(sIdx) + "]";
    step.caption = "SPFA (Bellman-Ford optimizado con cola): origen " + g.lbl(sIdx) + ".";
    pushStep(res, step);

    auto qStr = [&](std::queue<int> copy) {
        std::vector<int> items;
        while (!copy.empty()) { items.push_back(copy.front()); copy.pop(); }
        return joinLabels(g, items, ", ");
    };

    size_t relaxCount = 0;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        inQueue[u] = false;

        resetTransientEdges(step.edgeStates);
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.auxStructure = "Cola SPFA: " + qStr(q);
        step.caption = "Procesando " + g.lbl(u) + " (d=" + std::to_string(dist[u]) + ") desde cola SPFA.";
        pushStep(res, step);

        for (const auto& nb : g.adj[u]) {
            long long nd = dist[u] + nb.weight;
            step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Exploring;
            if (nd < dist[nb.to]) {
                dist[nb.to] = nd;
                parentNode[nb.to] = u;
                parentEdge[nb.to] = nb.edgeIdx;
                relaxCount++;
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Relaxed;
                step.vertexBadges[g.vid(nb.to)] = "d=" + std::to_string(nd);

                if (!inQueue[nb.to]) {
                    enqCount[nb.to]++;
                    if (enqCount[nb.to] >= g.n) {
                        step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Rejected;
                        step.vertexStates[g.vid(nb.to)] = VertexVisState::CycleError;
                        step.vertexStates[g.vid(u)] = VertexVisState::CycleError;
                        step.caption = "CICLO NEGATIVO DETECTADO por SPFA (" + g.lbl(nb.to) + " encolado >= V veces)!";
                        res.summary = step.caption;
                        pushStep(res, step);
                        return res;
                    }
                    q.push(nb.to);
                    inQueue[nb.to] = true;
                    step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                }
                step.auxStructure = "Cola SPFA: " + qStr(q);
                step.metrics = "Relajaciones: " + std::to_string(relaxCount);
                step.caption = "Relajado " + g.lbl(nb.to) + " a d=" + std::to_string(nd) + " y re-encolado.";
                pushStep(res, step);
            }
        }
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
    }

    emitPathResultStep(res, step, g, sIdx, tIdx, dist, parentEdge, parentNode, "SPFA");
    return res;
}

// -----------------------------------------------------------------------------
// 11. A* (Admissible 2D Euclidean Heuristic)
// -----------------------------------------------------------------------------
inline GraphAlgoResult runAStar(const GraphContext& g, int startId, int targetId) {
    GraphAlgoResult res;
    for (int ei = 0; ei < g.m; ++ei) {
        if (g.edgeWeight(ei) < 0) {
            res.valid = false;
            res.errorMessage = "A* requiere pesos no negativos. Usa Bellman-Ford o SPFA.";
            return res;
        }
    }

    int sIdx = g.idxOf(startId);
    int tIdx = g.idxOf(targetId);

    auto pixDist = [&](int a, int b) -> double {
        sf::Vector2f d = g.in.vertices[static_cast<size_t>(a)].pos - g.in.vertices[static_cast<size_t>(b)].pos;
        return std::sqrt(static_cast<double>(d.x * d.x + d.y * d.y));
    };

    // Scale pixel distance below the minimum edge weight/pixel ratio so h(u) is guaranteed admissible & consistent.
    double minRatio = 1e9;
    for (int ei = 0; ei < g.m; ++ei) {
        const auto& e = g.in.edges[static_cast<size_t>(ei)];
        int u = g.idxOf(e.fromId);
        int v = g.idxOf(e.toId);
        double pd = pixDist(u, v);
        if (pd > 5.0) {
            minRatio = std::min(minRatio, static_cast<double>(g.edgeWeight(ei)) / pd);
        }
    }
    double scale = (minRatio > 1e8) ? (1.0 / 80.0) : (minRatio * 0.90);
    auto heuristic = [&](int u) -> double { return scale * pixDist(u, tIdx); };

    constexpr double INFD = 1e15;
    std::vector<double> gScore(g.n, INFD), fScore(g.n, INFD);
    std::vector<int> parentNode(g.n, -1), parentEdge(g.n, -1);
    std::vector<bool> closed(g.n, false);

    using PQItem = std::pair<double, int>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> openSet;

    gScore[sIdx] = 0.0;
    fScore[sIdx] = heuristic(sIdx);
    openSet.push({fScore[sIdx], sIdx});

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.vertexBadges[g.vid(sIdx)] = "g=0 f=" + fmtNum(fScore[sIdx]);
    step.caption = "A*: heuristica euclidiana admisible h(u) hacia " + g.lbl(tIdx) + ".";
    pushStep(res, step);

    size_t expansions = 0;
    while (!openSet.empty()) {
        auto [fu, u] = openSet.top();
        openSet.pop();
        if (closed[u]) continue;
        closed[u] = true;
        expansions++;

        resetTransientEdges(step.edgeStates);
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.metrics = "Expansiones A*: " + std::to_string(expansions);
        step.caption = "Expandiendo " + g.lbl(u) + " (g=" + fmtNum(gScore[u]) + ", f=" + fmtNum(fu) + ").";
        pushStep(res, step);

        if (u == tIdx) break;

        for (const auto& nb : g.adj[u]) {
            if (closed[nb.to]) continue;
            double tentG = gScore[u] + static_cast<double>(nb.weight);
            step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Exploring;
            if (tentG < gScore[nb.to]) {
                gScore[nb.to] = tentG;
                double h = heuristic(nb.to);
                fScore[nb.to] = tentG + h;
                parentNode[nb.to] = u;
                parentEdge[nb.to] = nb.edgeIdx;
                openSet.push({fScore[nb.to], nb.to});
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Relaxed;
                step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                step.vertexBadges[g.vid(nb.to)] = "g=" + fmtNum(tentG) + " f=" + fmtNum(fScore[nb.to]);
                step.caption = "Actualiza " + g.lbl(nb.to) + ": g=" + fmtNum(tentG) + " + h=" + fmtNum(h) + " = " + fmtNum(fScore[nb.to]) + ".";
                pushStep(res, step);
            }
        }
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
    }

    std::vector<long long> intDist(g.n, std::numeric_limits<long long>::max() / 4);
    for (int i = 0; i < g.n; ++i) {
        if (gScore[i] < INFD * 0.5) intDist[i] = static_cast<long long>(std::llround(gScore[i]));
    }
    emitPathResultStep(res, step, g, sIdx, tIdx, intDist, parentEdge, parentNode, "A*");
    return res;
}

// -----------------------------------------------------------------------------
// 12. Floyd-Warshall (All-Pairs Shortest Paths)
// -----------------------------------------------------------------------------
inline GraphAlgoResult runFloydWarshall(const GraphContext& g, int startId, int targetId) {
    GraphAlgoResult res;
    int sIdx = g.idxOf(startId);
    int tIdx = g.idxOf(targetId);
    constexpr long long INF = std::numeric_limits<long long>::max() / 4;

    std::vector<std::vector<long long>> dist(g.n, std::vector<long long>(g.n, INF));
    std::vector<std::vector<int>> nextHop(g.n, std::vector<int>(g.n, -1));
    std::vector<std::vector<int>> nextEdge(g.n, std::vector<int>(g.n, -1));

    for (int i = 0; i < g.n; ++i) {
        dist[i][i] = 0;
        nextHop[i][i] = i;
    }
    for (int u = 0; u < g.n; ++u) {
        for (const auto& nb : g.adj[u]) {
            if (nb.weight < dist[u][nb.to]) {
                dist[u][nb.to] = nb.weight;
                nextHop[u][nb.to] = nb.to;
                nextEdge[u][nb.to] = nb.edgeIdx;
            }
        }
    }

    std::vector<std::string> labels;
    labels.reserve(g.n);
    for (int i = 0; i < g.n; ++i) labels.push_back(g.lbl(i));

    auto buildStrMatrix = [&]() {
        std::vector<std::vector<std::string>> mat(g.n, std::vector<std::string>(g.n, "INF"));
        for (int i = 0; i < g.n; ++i) {
            for (int j = 0; j < g.n; ++j) {
                if (dist[i][j] < INF) mat[i][j] = std::to_string(dist[i][j]);
            }
        }
        return mat;
    };

    GraphStep step = g.makeBaseStep();
    step.floydLabels = labels;
    step.floydMatrix = buildStrMatrix();
    step.floydPivotK = -1;
    step.caption = "Floyd-Warshall: matriz inicial de distancias (" + std::to_string(g.n) + "x" + std::to_string(g.n) + ").";
    pushStep(res, step);

    size_t improvements = 0;
    for (int k = 0; k < g.n; ++k) {
        for (int i = 0; i < g.n; ++i) step.vertexStates[g.vid(i)] = VertexVisState::Default;
        step.vertexStates[g.vid(k)] = VertexVisState::Current;
        step.floydPivotK = k;
        step.floydMatrix = buildStrMatrix();
        step.auxStructure = "Pivote k = " + g.lbl(k);
        step.caption = "Evaluando rutas usando pivote intermedio k = " + g.lbl(k) + "...";
        pushStep(res, step);

        for (int i = 0; i < g.n; ++i) {
            if (dist[i][k] >= INF) continue;
            for (int j = 0; j < g.n; ++j) {
                if (dist[k][j] >= INF) continue;
                long long cand = dist[i][k] + dist[k][j];
                if (cand < dist[i][j]) {
                    dist[i][j] = cand;
                    nextHop[i][j] = nextHop[i][k];
                    nextEdge[i][j] = nextEdge[i][k];
                    improvements++;
                    step.vertexStates[g.vid(i)] = VertexVisState::InFrontier;
                    step.vertexStates[g.vid(j)] = VertexVisState::Visited;
                    step.vertexStates[g.vid(k)] = VertexVisState::Current;
                    step.floydMatrix = buildStrMatrix();
                    step.metrics = "Mejoras: " + std::to_string(improvements);
                    step.caption = "Mejora d[" + g.lbl(i) + "][" + g.lbl(j) + "] via " + g.lbl(k) + " = " + std::to_string(cand) + ".";
                    pushStep(res, step);
                    step.vertexStates[g.vid(i)] = VertexVisState::Default;
                    step.vertexStates[g.vid(j)] = VertexVisState::Default;
                }
            }
        }
    }

    for (int i = 0; i < g.n; ++i) {
        if (dist[i][i] < 0) {
            step.vertexStates[g.vid(i)] = VertexVisState::CycleError;
            step.floydMatrix = buildStrMatrix();
            step.caption = "CICLO NEGATIVO DETECTADO en Floyd-Warshall (diagonal dist[" + g.lbl(i) + "][" + g.lbl(i) + "] = " + std::to_string(dist[i][i]) + ")!";
            res.summary = step.caption;
            pushStep(res, step);
            return res;
        }
    }

    for (auto& es : step.edgeStates) es = EdgeVisState::Dimmed;
    for (int i = 0; i < g.n; ++i) step.vertexStates[g.vid(i)] = VertexVisState::Visited;
    step.floydPivotK = -1;
    step.floydMatrix = buildStrMatrix();

    if (dist[sIdx][tIdx] >= INF) {
        step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
        step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
        step.caption = "Floyd-Warshall completo (sin ciclo negativo). " + g.lbl(sIdx) + " -> " + g.lbl(tIdx) + " inalcanzable.";
        res.summary = step.caption;
        pushStep(res, step);
        return res;
    }

    std::vector<int> path = {sIdx};
    int cur = sIdx;
    int guard = 0;
    while (cur != tIdx && nextHop[cur][tIdx] >= 0 && guard <= g.n) {
        int ei = nextEdge[cur][tIdx];
        if (ei >= 0) step.edgeStates[static_cast<size_t>(ei)] = EdgeVisState::FinalPath;
        step.vertexStates[g.vid(cur)] = VertexVisState::OnPath;
        cur = nextHop[cur][tIdx];
        path.push_back(cur);
        guard++;
    }
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.auxStructure = "Ruta " + g.lbl(sIdx) + "->" + g.lbl(tIdx) + ": " + joinLabels(g, path) + " (ver pestana Matriz Floyd-Warshall)";
    step.metrics = "Distancia minima: " + std::to_string(dist[sIdx][tIdx]);
    step.caption = "Floyd-Warshall completo! d[" + g.lbl(sIdx) + "][" + g.lbl(tIdx) + "] = " + std::to_string(dist[sIdx][tIdx]) + " (" + joinLabels(g, path) + ")";
    res.summary = step.caption;
    pushStep(res, step);
    return res;
}

// -----------------------------------------------------------------------------
// 13. DAG Shortest Path (Topological Relaxation)
// -----------------------------------------------------------------------------
inline GraphAlgoResult runDAGShortestPath(const GraphContext& g, int startId, int targetId) {
    GraphAlgoResult res;
    if (!g.in.directed) {
        res.valid = false;
        res.errorMessage = "Camino Minimo en DAG requiere un Grafo Dirigido Aciclico (activa 'Grafo Dirigido').";
        return res;
    }

    std::vector<int> indeg(g.n, 0);
    for (int u = 0; u < g.n; ++u) {
        for (const auto& nb : g.adj[u]) indeg[nb.to]++;
    }
    std::queue<int> q;
    for (int i = 0; i < g.n; ++i) {
        if (indeg[i] == 0) q.push(i);
    }
    std::vector<int> topo;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        topo.push_back(u);
        for (const auto& nb : g.adj[u]) {
            if (--indeg[nb.to] == 0) q.push(nb.to);
        }
    }
    if (static_cast<int>(topo.size()) < g.n) {
        res.valid = false;
        res.errorMessage = "El grafo contiene un ciclo (no es un DAG). Usa Bellman-Ford o SPFA.";
        return res;
    }

    int sIdx = g.idxOf(startId);
    int tIdx = g.idxOf(targetId);
    constexpr long long INF = std::numeric_limits<long long>::max() / 4;
    std::vector<long long> dist(g.n, INF);
    std::vector<int> parentNode(g.n, -1), parentEdge(g.n, -1);
    dist[sIdx] = 0;

    GraphStep step = g.makeBaseStep();
    step.vertexStates[g.vid(sIdx)] = VertexVisState::Start;
    step.vertexStates[g.vid(tIdx)] = VertexVisState::Target;
    step.vertexBadges[g.vid(sIdx)] = "d=0";
    step.auxStructure = "Orden Topologico: " + joinLabels(g, topo);
    step.caption = "DAG Shortest Path: relajando en orden topologico O(V + E).";
    pushStep(res, step);

    size_t relaxCount = 0;
    for (int u : topo) {
        resetTransientEdges(step.edgeStates);
        if (dist[u] >= INF) continue;
        step.vertexStates[g.vid(u)] = VertexVisState::Current;
        step.caption = "Relajando salientes de " + g.lbl(u) + " (d=" + std::to_string(dist[u]) + ").";
        pushStep(res, step);

        for (const auto& nb : g.adj[u]) {
            long long nd = dist[u] + nb.weight;
            step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Exploring;
            if (nd < dist[nb.to]) {
                dist[nb.to] = nd;
                parentNode[nb.to] = u;
                parentEdge[nb.to] = nb.edgeIdx;
                relaxCount++;
                step.edgeStates[static_cast<size_t>(nb.edgeIdx)] = EdgeVisState::Relaxed;
                step.vertexStates[g.vid(nb.to)] = VertexVisState::InFrontier;
                step.vertexBadges[g.vid(nb.to)] = "d=" + std::to_string(nd);
                step.metrics = "Relajaciones: " + std::to_string(relaxCount);
                step.caption = "DAG relaja " + g.lbl(u) + " -> " + g.lbl(nb.to) + ": d=" + std::to_string(nd) + ".";
                pushStep(res, step);
            }
        }
        step.vertexStates[g.vid(u)] = VertexVisState::Visited;
    }

    emitPathResultStep(res, step, g, sIdx, tIdx, dist, parentEdge, parentNode, "DAG Shortest Path");
    return res;
}

} // namespace detail

/**
 * @brief Executes @p algo on the provided graph snapshot and returns its step timeline.
 */
inline GraphAlgoResult run(GraphAlgo algo, const AlgoGraphInput& input, int startId, int targetId) {
    GraphAlgoResult err;
    if (input.vertices.empty()) {
        err.valid = false;
        err.errorMessage = "El grafo esta vacio. Agrega vertices o carga un ejemplo.";
        return err;
    }

    detail::GraphContext g(input);
    switch (algo) {
        case GraphAlgo::BFS:             return detail::runBFS(g, startId);
        case GraphAlgo::DFS:             return detail::runDFS(g, startId);
        case GraphAlgo::TopoKahn:        return detail::runTopoKahn(g);
        case GraphAlgo::TopoDFS:         return detail::runTopoPostOrderDFS(g, false);
        case GraphAlgo::TopoInverse:     return detail::runTopoPostOrderDFS(g, true);
        case GraphAlgo::KruskalMST:      return detail::runKruskalMST(g);
        case GraphAlgo::PrimMST:         return detail::runPrimMST(g, startId);
        case GraphAlgo::Dijkstra:        return detail::runDijkstra(g, startId, targetId);
        case GraphAlgo::BellmanFord:     return detail::runBellmanFord(g, startId, targetId);
        case GraphAlgo::SPFA:            return detail::runSPFA(g, startId, targetId);
        case GraphAlgo::AStar:           return detail::runAStar(g, startId, targetId);
        case GraphAlgo::FloydWarshall:   return detail::runFloydWarshall(g, startId, targetId);
        case GraphAlgo::DAGShortestPath: return detail::runDAGShortestPath(g, startId, targetId);
    }
    return detail::runBFS(g, startId);
}

} // namespace GraphAlgorithms
