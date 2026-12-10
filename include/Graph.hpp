/**
 * @file Graph.hpp
 * @brief Interactive graph model supporting vertex dragging, directed/weighted edges, 6 didactic presets, and algorithm overlays.
 */
#pragma once
#include <SFML/Graphics.hpp>
#include "VisualNode.hpp"
#include "DrawUtils.hpp"
#include "GraphAlgorithms.hpp"
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <cmath>
#include <algorithm>

/** @brief Vertex node rendered as a draggable circle in world coordinates. */
struct GraphVertex {
    int id = 0;
    std::string label;
    sf::Vector2f pos{0.f, 0.f};
    std::unique_ptr<VisualNode> visual;
};

/** @brief Directed or undirected edge between two vertex IDs with an integer weight. */
struct GraphEdge {
    int fromId = 0;
    int toId = 0;
    int weight = 1;
};

/**
 * @brief Interactive graph supporting draggable vertices, directed/weighted edges, circular layout, and algorithm overlays.
 */
class Graph {
private:
    static constexpr float NODE_RADIUS = 32.f;

    const sf::Font& font;
    std::vector<GraphVertex> vertices;
    std::vector<GraphEdge> edges;
    int nextId = 1;
    int autoNameCounter = 0;

    bool directed = false;
    bool weighted = true;
    sf::Color vertexColor = sf::Color(58, 134, 212);
    int draggedVertexId = -1;
    int hoveredVertexId = -1;

    // Algorithm playback overlay state
    bool algoOverlayActive = false;
    std::unordered_map<int, VertexVisState> activeVertexStates;
    std::unordered_map<int, std::string> activeVertexBadges;
    std::vector<EdgeVisState> activeEdgeStates;

    std::string nextDefaultLabel() {
        int idx = autoNameCounter++;
        std::string res;
        do {
            res = static_cast<char>('A' + (idx % 26)) + res;
            idx = idx / 26 - 1;
        } while (idx >= 0);
        return res;
    }

    int findIndexById(int id) const {
        for (size_t i = 0; i < vertices.size(); ++i) {
            if (vertices[i].id == id) return static_cast<int>(i);
        }
        return -1;
    }

    bool hasOppositeEdge(int u, int v) const {
        for (const auto& e : edges) {
            if (e.fromId == v && e.toId == u) return true;
        }
        return false;
    }

    sf::Color colorForVertexState(VertexVisState st) const {
        switch (st) {
            case VertexVisState::Start:      return sf::Color(20, 175, 195);
            case VertexVisState::Target:     return sf::Color(178, 72, 200);
            case VertexVisState::InFrontier: return sf::Color(230, 162, 24);
            case VertexVisState::Current:    return sf::Color(235, 92, 52);
            case VertexVisState::Visited:    return sf::Color(38, 165, 96);
            case VertexVisState::OnPath:     return sf::Color(46, 212, 118);
            case VertexVisState::CycleError: return sf::Color(220, 48, 48);
            case VertexVisState::Default:    return vertexColor;
        }
        return vertexColor;
    }

    std::pair<sf::Color, float> styleForEdgeState(EdgeVisState st) const {
        switch (st) {
            case EdgeVisState::Dimmed:    return {sf::Color(110, 125, 150, 95), 2.0f};
            case EdgeVisState::Exploring: return {sf::Color(245, 210, 45, 245), 4.4f};
            case EdgeVisState::Relaxed:   return {sf::Color(35, 215, 235, 245), 4.4f};
            case EdgeVisState::Accepted:  return {sf::Color(52, 210, 115, 245), 4.4f};
            case EdgeVisState::Rejected:  return {sf::Color(232, 65, 65, 245), 4.2f};
            case EdgeVisState::FinalPath: return {sf::Color(55, 232, 130, 255), 5.4f};
            case EdgeVisState::Default:   return {sf::Color(175, 200, 232, 225), 2.8f};
        }
        return {sf::Color(175, 200, 232, 225), 2.8f};
    }

    void drawWeightBadge(sf::RenderWindow& window, sf::Vector2f pos, int w, EdgeVisState est = EdgeVisState::Default) const {
        std::string txt = std::to_string(w);
        sf::Text label(font, txt, 13);
        sf::FloatRect b = label.getLocalBounds();
        sf::Vector2f pillSize(std::max(22.f, b.size.x + 12.f), 20.f);

        std::uint8_t alpha = (est == EdgeVisState::Dimmed) ? 115 : 238;
        sf::RectangleShape bg(pillSize);
        bg.setOrigin({pillSize.x * 0.5f, pillSize.y * 0.5f});
        bg.setPosition(pos);
        bg.setFillColor(sf::Color(22, 26, 36, alpha));
        bg.setOutlineThickness((est == EdgeVisState::FinalPath) ? 2.0f : 1.2f);
        bg.setOutlineColor(est == EdgeVisState::FinalPath ? sf::Color(55, 232, 130, alpha) : sf::Color(110, 145, 195, alpha));
        window.draw(bg);

        label.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        label.setPosition(pos);
        label.setFillColor(sf::Color(250, 220, 120, alpha));
        window.draw(label);
    }

public:
    explicit Graph(const sf::Font& f) : font(f) {
        loadPreset(0);
    }

    bool& getDirectedRef() { return directed; }
    bool& getWeightedRef() { return weighted; }
    bool isDirected() const { return directed; }
    bool isWeighted() const { return weighted; }
    bool isAlgoOverlayActive() const { return algoOverlayActive; }
    sf::Color getVertexColor() const { return vertexColor; }
    const std::vector<GraphVertex>& getVertices() const { return vertices; }
    const std::vector<GraphEdge>& getEdges() const { return edges; }
    int getDraggedId() const { return draggedVertexId; }

    void setDirected(bool d) { directed = d; }
    void setWeighted(bool w) { weighted = w; }
    void setDraggedVertex(int id) { draggedVertexId = id; }
    void setHoveredVertex(int id) { hoveredVertexId = id; }

    void setVertexColor(sf::Color c) {
        vertexColor = c;
        if (!algoOverlayActive) {
            for (auto& v : vertices) {
                if (v.visual) v.visual->setBaseColor(c);
            }
        }
    }

    /** @brief Exports a lightweight snapshot for GraphAlgorithms::run(). */
    AlgoGraphInput toAlgoInput() const {
        AlgoGraphInput out;
        out.directed = directed;
        out.weighted = weighted;
        out.vertices.reserve(vertices.size());
        for (const auto& v : vertices) {
            out.vertices.push_back({v.id, v.label, v.pos});
        }
        out.edges.reserve(edges.size());
        for (const auto& e : edges) {
            out.edges.push_back({e.fromId, e.toId, e.weight});
        }
        return out;
    }

    /** @brief Applies visual vertex/edge roles and sub-labels from a recorded GraphStep. */
    void applyAlgoStep(const GraphStep& step) {
        algoOverlayActive = true;
        activeVertexStates = step.vertexStates;
        activeVertexBadges = step.vertexBadges;
        activeEdgeStates = step.edgeStates;
        for (auto& v : vertices) {
            if (!v.visual) continue;
            auto itB = activeVertexBadges.find(v.id);
            v.visual->setSubString((itB != activeVertexBadges.end()) ? itB->second : "");
        }
    }

    /** @brief Clears the algorithm overlay and restores normal resting colors and labels. */
    void clearAlgoOverlay() {
        algoOverlayActive = false;
        activeVertexStates.clear();
        activeVertexBadges.clear();
        activeEdgeStates.clear();
        for (auto& v : vertices) {
            if (v.visual) {
                v.visual->setBaseColor(vertexColor);
                v.visual->setSubString("");
            }
        }
    }

    int addVertex(const std::string& customLabel = "", sf::Vector2f initialPos = {780.f, 360.f}) {
        std::string lbl = customLabel.empty() ? nextDefaultLabel() : customLabel;
        for (const auto& v : vertices) {
            if (v.label == lbl) return v.id;
        }
        GraphVertex gv;
        gv.id = nextId++;
        gv.label = lbl;
        gv.pos = initialPos;
        gv.visual = std::make_unique<VisualNode>(lbl, font, NODE_RADIUS, vertexColor);
        gv.visual->setSpawnPosition(initialPos);
        int createdId = gv.id;
        vertices.push_back(std::move(gv));
        return createdId;
    }

    void removeVertex(int id) {
        clearAlgoOverlay();
        edges.erase(std::remove_if(edges.begin(), edges.end(),
                                   [id](const GraphEdge& e) { return e.fromId == id || e.toId == id; }),
                    edges.end());
        vertices.erase(std::remove_if(vertices.begin(), vertices.end(),
                                      [id](const GraphVertex& v) { return v.id == id; }),
                       vertices.end());
        if (draggedVertexId == id) draggedVertexId = -1;
        if (hoveredVertexId == id) hoveredVertexId = -1;
    }

    void addEdge(int fromId, int toId, int weight = 1) {
        if (findIndexById(fromId) < 0 || findIndexById(toId) < 0) return;
        for (auto& e : edges) {
            bool sameDir = (e.fromId == fromId && e.toId == toId);
            bool sameUndir = (!directed && e.fromId == toId && e.toId == fromId);
            if (sameDir || sameUndir) {
                e.weight = weight;
                return;
            }
        }
        edges.push_back({fromId, toId, weight});
    }

    void removeEdge(int fromId, int toId) {
        edges.erase(std::remove_if(edges.begin(), edges.end(),
                                   [&](const GraphEdge& e) {
                                       if (e.fromId == fromId && e.toId == toId) return true;
                                       if (!directed && e.fromId == toId && e.toId == fromId) return true;
                                       return false;
                                   }),
                    edges.end());
    }

    /** @brief Places all vertices evenly on a circle centered at @p center. */
    void arrangeCircular(sf::Vector2f center = {780.f, 360.f}, float radius = 215.f) {
        if (vertices.empty()) return;
        if (vertices.size() == 1) {
            vertices[0].pos = center;
            if (vertices[0].visual) vertices[0].visual->setTargetPosition(center);
            return;
        }
        constexpr float PI = 3.14159265358979f;
        float r = std::min(285.f, std::max(145.f, radius + static_cast<float>(vertices.size()) * 10.f));
        for (size_t i = 0; i < vertices.size(); ++i) {
            float angle = -PI / 2.f + static_cast<float>(i) * (2.f * PI / static_cast<float>(vertices.size()));
            sf::Vector2f p(center.x + r * std::cos(angle), center.y + r * std::sin(angle));
            vertices[i].pos = p;
            if (vertices[i].visual) vertices[i].visual->setTargetPosition(p);
        }
    }

    int findVertexAt(sf::Vector2f worldPos) const {
        for (int i = static_cast<int>(vertices.size()) - 1; i >= 0; --i) {
            sf::Vector2f vp = vertices[static_cast<size_t>(i)].visual
                                  ? vertices[static_cast<size_t>(i)].visual->getPosition()
                                  : vertices[static_cast<size_t>(i)].pos;
            sf::Vector2f d = worldPos - vp;
            if (d.x * d.x + d.y * d.y <= (NODE_RADIUS + 4.f) * (NODE_RADIUS + 4.f)) {
                return vertices[static_cast<size_t>(i)].id;
            }
        }
        return -1;
    }

    void moveVertex(int id, sf::Vector2f newPos) {
        int idx = findIndexById(id);
        if (idx < 0) return;
        auto& v = vertices[static_cast<size_t>(idx)];
        v.pos = newPos;
        if (v.visual) v.visual->setSpawnPosition(newPos);
    }

    void clear() {
        clearAlgoOverlay();
        vertices.clear();
        edges.clear();
        nextId = 1;
        autoNameCounter = 0;
        draggedVertexId = -1;
        hoveredVertexId = -1;
    }

    /**
     * @brief Loads one of 6 didactic presets covering traversals, DAGs, negative weights, cycles, and MSTs.
     */
    void loadPreset(int presetIdx) {
        clear();
        if (presetIdx == 0) {
            // 0: Undirected weighted network (BFS, DFS, Dijkstra, A*, Prim, Kruskal)
            directed = false;
            weighted = true;
            int a = addVertex("A", {550.f, 230.f});
            int b = addVertex("B", {770.f, 165.f});
            int c = addVertex("C", {585.f, 455.f});
            int d = addVertex("D", {815.f, 340.f});
            int e = addVertex("E", {820.f, 515.f});
            int f = addVertex("F", {1030.f, 350.f});
            addEdge(a, b, 4); addEdge(a, c, 2); addEdge(b, c, 1);
            addEdge(b, d, 5); addEdge(c, e, 8); addEdge(d, e, 3);
            addEdge(d, f, 6); addEdge(e, f, 2);
        } else if (presetIdx == 1) {
            // 1: Academic DAG (Kahn, Topo DFS, Topo Inverse, DAG Shortest Path)
            directed = true;
            weighted = true;
            int a = addVertex("A", {475.f, 220.f});
            int b = addVertex("B", {475.f, 440.f});
            int c = addVertex("C", {665.f, 175.f});
            int d = addVertex("D", {680.f, 345.f});
            int e = addVertex("E", {680.f, 515.f});
            int f = addVertex("F", {900.f, 260.f});
            int g = addVertex("G", {1070.f, 370.f});
            addEdge(a, c, 3); addEdge(a, d, 6); addEdge(b, d, 2);
            addEdge(b, e, 5); addEdge(c, f, 4); addEdge(d, f, 1);
            addEdge(d, g, 7); addEdge(e, g, 2); addEdge(f, g, 3);
        } else if (presetIdx == 2) {
            // 2: Directed with negative weights (no negative cycles -> Bellman-Ford, SPFA, Floyd-Warshall)
            directed = true;
            weighted = true;
            int a = addVertex("A", {500.f, 355.f});
            int b = addVertex("B", {700.f, 195.f});
            int c = addVertex("C", {700.f, 510.f});
            int d = addVertex("D", {920.f, 230.f});
            int e = addVertex("E", {1055.f, 390.f});
            addEdge(a, b, 6); addEdge(a, c, 7);
            addEdge(b, d, 5); addEdge(b, c, 8);
            addEdge(c, d, -4); addEdge(d, b, -2);
            addEdge(c, e, 9); addEdge(d, e, 2);
        } else if (presetIdx == 3) {
            // 3: Directed with reachable negative cycle (demonstrates Bellman-Ford / SPFA / Floyd cycle detection)
            directed = true;
            weighted = true;
            int a = addVertex("A", {510.f, 360.f});
            int b = addVertex("B", {720.f, 220.f});
            int c = addVertex("C", {950.f, 220.f});
            int d = addVertex("D", {835.f, 470.f});
            addEdge(a, b, 4);
            addEdge(b, c, 2);
            addEdge(c, d, -5);
            addEdge(d, b, 1); // Cycle B->C->D->B has weight -2
        } else if (presetIdx == 4) {
            // 4: Directed cyclic graph (demonstrates Topo Sort cycle detection & BFS/DFS on cycles)
            directed = true;
            weighted = true;
            int a = addVertex("A"); int b = addVertex("B"); int c = addVertex("C");
            int d = addVertex("D"); int e = addVertex("E");
            arrangeCircular({780.f, 360.f}, 190.f);
            addEdge(a, b, 3); addEdge(b, c, 7); addEdge(c, d, 2);
            addEdge(d, e, 5); addEdge(e, a, 9); addEdge(a, c, 4);
            addEdge(d, b, 6);
        } else {
            // 5: Complete weighted K5 (great stress test for Prim, Kruskal, Floyd-Warshall)
            directed = false;
            weighted = true;
            int ids[5];
            for (int i = 0; i < 5; ++i) ids[i] = addVertex();
            arrangeCircular({780.f, 360.f}, 195.f);
            for (int i = 0; i < 5; ++i) {
                for (int j = i + 1; j < 5; ++j) {
                    addEdge(ids[i], ids[j], (i * 3 + j * 2) % 9 + 1);
                }
            }
        }
        update(10.f);
    }

    void update(float dt) {
        for (auto& v : vertices) {
            if (!v.visual) continue;
            v.visual->update(dt);
            v.pos = v.visual->getPosition();

            if (algoOverlayActive) {
                auto itS = activeVertexStates.find(v.id);
                VertexVisState vst = (itS != activeVertexStates.end()) ? itS->second : VertexVisState::Default;
                v.visual->setBaseColor(colorForVertexState(vst));

                if (v.id == draggedVertexId) {
                    v.visual->setOutlineColor(sf::Color(46, 204, 113));
                } else if (v.id == hoveredVertexId) {
                    v.visual->setOutlineColor(sf::Color(241, 196, 15));
                } else if (vst == VertexVisState::OnPath) {
                    v.visual->setOutlineColor(sf::Color(255, 235, 110));
                } else {
                    v.visual->setOutlineColor(sf::Color(235, 240, 250));
                }
            } else {
                if (v.id == draggedVertexId) {
                    v.visual->setOutlineColor(sf::Color(46, 204, 113));
                } else if (v.id == hoveredVertexId) {
                    v.visual->setOutlineColor(sf::Color(241, 196, 15));
                } else {
                    v.visual->setOutlineColor(sf::Color(235, 240, 250));
                }
            }
        }
    }

    void draw(sf::RenderWindow& window) const {
        sf::Text banner(font, "Grafos y Algoritmos  |  Arrastra cualquier nodo con Click Izquierdo", 16);
        sf::FloatRect bb = banner.getLocalBounds();
        banner.setOrigin({bb.position.x + bb.size.x * 0.5f, bb.position.y + bb.size.y * 0.5f});
        banner.setPosition({780.f, 30.f});
        banner.setFillColor(sf::Color(175, 215, 250));
        window.draw(banner);

        for (size_t ei = 0; ei < edges.size(); ++ei) {
            const auto& e = edges[ei];
            int ui = findIndexById(e.fromId);
            int vi = findIndexById(e.toId);
            if (ui < 0 || vi < 0) continue;
            sf::Vector2f p1 = vertices[static_cast<size_t>(ui)].pos;
            sf::Vector2f p2 = vertices[static_cast<size_t>(vi)].pos;

            EdgeVisState est = (algoOverlayActive && ei < activeEdgeStates.size())
                                   ? activeEdgeStates[ei]
                                   : EdgeVisState::Default;
            auto [edgeCol, thickness] = styleForEdgeState(est);

            if (e.fromId == e.toId) {
                DrawUtils::drawSelfLoop(window, p1, NODE_RADIUS, edgeCol);
                if (weighted) {
                    drawWeightBadge(window, {p1.x, p1.y - NODE_RADIUS * 1.95f}, e.weight, est);
                }
                continue;
            }

            sf::Vector2f diff = p2 - p1;
            float len = std::sqrt(diff.x * diff.x + diff.y * diff.y);
            if (len < 1.f) continue;
            sf::Vector2f unit = diff / len;
            sf::Vector2f perp(-unit.y, unit.x);

            bool bidir = directed && hasOppositeEdge(e.fromId, e.toId);
            sf::Vector2f off = bidir ? (perp * 8.5f) : sf::Vector2f(0.f, 0.f);

            if (directed) {
                float headSz = (est == EdgeVisState::FinalPath || est == EdgeVisState::Accepted) ? 12.f : 10.f;
                DrawUtils::drawArrow(window, p1 + off, p2 + off, edgeCol, NODE_RADIUS, NODE_RADIUS + 2.f, headSz);
            } else {
                DrawUtils::drawColoredEdge(window, p1, p2, edgeCol, thickness, NODE_RADIUS, NODE_RADIUS);
            }

            if (weighted) {
                sf::Vector2f mid = (p1 + p2) * 0.5f + (bidir ? (perp * 20.f) : sf::Vector2f(0.f, 0.f));
                drawWeightBadge(window, mid, e.weight, est);
            }
        }

        for (const auto& v : vertices) {
            if (v.visual) window.draw(*v.visual);
        }
    }
};
