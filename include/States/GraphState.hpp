/**
 * @file GraphState.hpp
 * @brief Interactive Graph Visualizer & 13-Algorithm Suite with Slide Mode, vertex dragging, and live inspector.
 */
#pragma once
#include "State.hpp"
#include "Graph.hpp"
#include "GraphAlgorithms.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

/**
 * @brief UI state hosting interactive Graph editing, all 13 graph algorithms, Slide Mode, and live inspection tabs.
 */
class GraphState : public State {
private:
    Graph graph;
    CameraController camera;

    char vertexLabelBuf[24] = "";
    int fromComboIdx = 0;
    int toComboIdx = 0;
    int delVertexIdx = 0;
    int edgeWeight = 5;
    int presetIdx = 0;

    // Algorithm playback controls
    int selectedAlgo = 0;
    int startNodeIdx = 0;
    int targetNodeIdx = 1;
    GraphAlgoResult algoResult;
    size_t algoStepIdx = 0;
    bool algoPlaying = false;
    float algoSpeed = 1.8f;
    float algoAccum = 0.f;
    std::string algoStatus = "Selecciona un algoritmo y presiona Ejecutar.";

    bool showAdjPanel = true;
    bool slideMode = false;

    static std::string trimmed(const char* s) {
        std::string str(s);
        size_t a = str.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = str.find_last_not_of(" \t\r\n");
        return str.substr(a, b - a + 1);
    }

    void clearAlgoPlayback() {
        algoResult = GraphAlgoResult{};
        algoStepIdx = 0;
        algoPlaying = false;
        algoAccum = 0.f;
        graph.clearAlgoOverlay();
        algoStatus = "Listo para ejecutar algoritmo.";
    }

    void goToAlgoStep(size_t idx) {
        if (algoResult.steps.empty()) return;
        size_t clamped = std::min(idx, algoResult.steps.size() - 1);
        algoStepIdx = clamped;
        graph.applyAlgoStep(algoResult.steps[clamped]);
        algoStatus = algoResult.steps[clamped].caption;
        if (clamped + 1 >= algoResult.steps.size()) {
            algoPlaying = false;
        }
    }

    void runSelectedAlgorithm(bool autoPlay) {
        const auto& verts = graph.getVertices();
        if (verts.empty()) {
            algoStatus = "El grafo esta vacio. Agrega vertices primero.";
            return;
        }
        startNodeIdx = std::clamp(startNodeIdx, 0, static_cast<int>(verts.size()) - 1);
        targetNodeIdx = std::clamp(targetNodeIdx, 0, static_cast<int>(verts.size()) - 1);

        int startId = verts[static_cast<size_t>(startNodeIdx)].id;
        int targetId = verts[static_cast<size_t>(targetNodeIdx)].id;

        algoResult = GraphAlgorithms::run(static_cast<GraphAlgo>(selectedAlgo), graph.toAlgoInput(), startId, targetId);
        algoStepIdx = 0;
        algoAccum = 0.f;

        if (!algoResult.valid) {
            algoPlaying = false;
            graph.clearAlgoOverlay();
            algoStatus = "Error: " + algoResult.errorMessage;
            return;
        }
        if (!algoResult.steps.empty()) {
            goToAlgoStep(0);
            algoPlaying = autoPlay && (algoResult.steps.size() > 1);
        }
    }

    void renderGraphInspectorWindow() {
        const auto& verts = graph.getVertices();
        const auto& edges = graph.getEdges();

        ImVec2 disp = ImGui::GetIO().DisplaySize;
        float winW = std::min(430.f, disp.x * 0.36f);
        float winH = std::min(295.f, disp.y * 0.42f);
        ImVec2 anchorPos = slideMode ? ImVec2(disp.x - 14.f, 14.f) : ImVec2(disp.x - 14.f, disp.y - 14.f);
        ImVec2 anchorPivot = slideMode ? ImVec2(1.f, 0.f) : ImVec2(1.f, 1.f);
        ImGui::SetNextWindowPos(anchorPos, ImGuiCond_Always, anchorPivot);
        ImGui::SetNextWindowSize(ImVec2(winW, winH), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowBgAlpha(0.90f);

        if (ImGui::Begin("Inspector del Grafo", &showAdjPanel)) {
            if (ImGui::BeginTabBar("##GraphInspectorTabs")) {
                if (ImGui::BeginTabItem("Traza / Estado")) {
                    if (algoResult.steps.empty()) {
                        ImGui::TextColored(ImVec4(0.60f, 0.85f, 1.0f, 1.0f), "Estado:");
                        ImGui::TextWrapped("%s", algoStatus.c_str());
                        ImGui::Spacing();
                        ImGui::TextDisabled("Vertices: %zu  |  Aristas: %zu", verts.size(), edges.size());
                        ImGui::TextDisabled("Tipo: %s | %s",
                                           graph.isDirected() ? "Dirigido" : "No Dirigido",
                                           graph.isWeighted() ? "Ponderado" : "Sin Pesos");
                    } else {
                        const auto& st = algoResult.steps[algoStepIdx];
                        ImGui::TextColored(ImVec4(0.98f, 0.84f, 0.38f, 1.0f),
                                           "%s  (Paso %zu / %zu)",
                                           GraphAlgorithms::algoDisplayName(static_cast<GraphAlgo>(selectedAlgo)),
                                           algoStepIdx + 1, algoResult.steps.size());
                        ImGui::Separator();
                        if (!st.auxStructure.empty()) {
                            ImGui::TextColored(ImVec4(0.45f, 0.90f, 0.78f, 1.0f), "Estructura Auxiliar:");
                            ImGui::TextWrapped("%s", st.auxStructure.c_str());
                        }
                        if (!st.metrics.empty()) {
                            ImGui::TextColored(ImVec4(0.65f, 0.82f, 1.0f, 1.0f), "Metricas: %s", st.metrics.c_str());
                        }
                        ImGui::Spacing();
                        ImGui::TextWrapped("%s", st.caption.c_str());
                    }
                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Lista Ady.")) {
                    if (verts.empty()) {
                        ImGui::TextDisabled("(Grafo vacio)");
                    } else {
                        for (const auto& v : verts) {
                            std::string line = v.label + " -> ";
                            bool first = true;
                            for (const auto& e : edges) {
                                int nbrId = -1;
                                if (e.fromId == v.id) nbrId = e.toId;
                                else if (!graph.isDirected() && e.toId == v.id && e.fromId != v.id) nbrId = e.fromId;
                                if (nbrId < 0) continue;

                                std::string nbrName = "?";
                                for (const auto& u : verts) {
                                    if (u.id == nbrId) { nbrName = u.label; break; }
                                }
                                if (!first) line += ", ";
                                first = false;
                                line += nbrName;
                                if (graph.isWeighted()) {
                                    line += "(" + std::to_string(e.weight) + ")";
                                }
                            }
                            if (first) line += "NULL";
                            ImGui::TextUnformatted(line.c_str());
                        }
                    }
                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Matriz Ady.")) {
                    if (verts.empty()) {
                        ImGui::TextDisabled("(Grafo vacio)");
                    } else {
                        int n = static_cast<int>(verts.size());
                        if (n > 14) {
                            ImGui::TextDisabled("Mostrando primeros 14 vertices.");
                            n = 14;
                        }
                        if (ImGui::BeginTable("AdjMatrix", n + 1, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX)) {
                            ImGui::TableSetupColumn(" ");
                            for (int j = 0; j < n; ++j) ImGui::TableSetupColumn(verts[j].label.c_str());
                            ImGui::TableHeadersRow();

                            for (int i = 0; i < n; ++i) {
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0);
                                ImGui::TextColored(ImVec4(0.6f, 0.85f, 1.f, 1.f), "%s", verts[i].label.c_str());
                                for (int j = 0; j < n; ++j) {
                                    ImGui::TableSetColumnIndex(j + 1);
                                    bool found = false;
                                    int w = 0;
                                    for (const auto& e : edges) {
                                        if ((e.fromId == verts[i].id && e.toId == verts[j].id) ||
                                            (!graph.isDirected() && e.fromId == verts[j].id && e.toId == verts[i].id)) {
                                            found = true;
                                            w = e.weight;
                                            break;
                                        }
                                    }
                                    if (found) {
                                        std::string cell = graph.isWeighted() ? std::to_string(w) : "1";
                                        ImGui::TextColored(ImVec4(0.35f, 0.92f, 0.55f, 1.f), "%s", cell.c_str());
                                    } else {
                                        ImGui::TextDisabled("0");
                                    }
                                }
                            }
                            ImGui::EndTable();
                        }
                    }
                    ImGui::EndTabItem();
                }

                if (!algoResult.steps.empty() && !algoResult.steps[algoStepIdx].floydMatrix.empty()) {
                    if (ImGui::BeginTabItem("Matriz Floyd")) {
                        const auto& st = algoResult.steps[algoStepIdx];
                        int n = static_cast<int>(st.floydLabels.size());
                        if (st.floydPivotK >= 0 && st.floydPivotK < n) {
                            ImGui::TextColored(ImVec4(0.95f, 0.78f, 0.25f, 1.f), "Pivote k = %s", st.floydLabels[st.floydPivotK].c_str());
                        }
                        if (n > 0 && ImGui::BeginTable("FloydMatrixTbl", n + 1, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollX)) {
                            ImGui::TableSetupColumn("d");
                            for (int j = 0; j < n; ++j) ImGui::TableSetupColumn(st.floydLabels[j].c_str());
                            ImGui::TableHeadersRow();

                            for (int i = 0; i < n; ++i) {
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0);
                                ImVec4 hdrCol = (i == st.floydPivotK) ? ImVec4(0.95f, 0.78f, 0.25f, 1.f) : ImVec4(0.6f, 0.85f, 1.f, 1.f);
                                ImGui::TextColored(hdrCol, "%s", st.floydLabels[i].c_str());
                                for (int j = 0; j < n; ++j) {
                                    ImGui::TableSetColumnIndex(j + 1);
                                    const std::string& val = st.floydMatrix[i][j];
                                    if (val == "INF") {
                                        ImGui::TextDisabled("INF");
                                    } else if (i == j && !val.empty() && val[0] == '-') {
                                        ImGui::TextColored(ImVec4(0.95f, 0.30f, 0.30f, 1.f), "%s", val.c_str());
                                    } else if (i == st.floydPivotK || j == st.floydPivotK) {
                                        ImGui::TextColored(ImVec4(0.95f, 0.82f, 0.35f, 1.f), "%s", val.c_str());
                                    } else {
                                        ImGui::TextColored(ImVec4(0.45f, 0.92f, 0.65f, 1.f), "%s", val.c_str());
                                    }
                                }
                            }
                            ImGui::EndTable();
                        }
                        ImGui::EndTabItem();
                    }
                }
                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }

public:
    explicit GraphState(const sf::Font& f)
        : graph(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);

        if (slideMode && !ImGui::GetIO().WantTextInput) {
            if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
                if (kp->code == sf::Keyboard::Key::Right || kp->code == sf::Keyboard::Key::Space) {
                    if (algoResult.steps.empty()) runSelectedAlgorithm(false);
                    else if (algoStepIdx + 1 < algoResult.steps.size()) { algoPlaying = false; goToAlgoStep(algoStepIdx + 1); }
                } else if (kp->code == sf::Keyboard::Key::Left) {
                    if (!algoResult.steps.empty() && algoStepIdx > 0) { algoPlaying = false; goToAlgoStep(algoStepIdx - 1); }
                } else if (kp->code == sf::Keyboard::Key::Escape) {
                    slideMode = false;
                    camera.setDefaultCenter({660.f, 360.f}, true);
                }
            }
        }

        if (!ImGui::GetIO().WantCaptureMouse) {
            if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>()) {
                if (mb->button == sf::Mouse::Button::Left) {
                    sf::Vector2f worldPos = window.mapPixelToCoords(mb->position, camera.getView());
                    int hit = graph.findVertexAt(worldPos);
                    graph.setDraggedVertex(hit);
                }
            }
            if (const auto* mb = event.getIf<sf::Event::MouseButtonReleased>()) {
                if (mb->button == sf::Mouse::Button::Left) {
                    graph.setDraggedVertex(-1);
                }
            }
            if (const auto* mm = event.getIf<sf::Event::MouseMoved>()) {
                sf::Vector2f worldPos = window.mapPixelToCoords(mm->position, camera.getView());
                if (graph.getDraggedId() >= 0) {
                    graph.moveVertex(graph.getDraggedId(), worldPos);
                } else {
                    graph.setHoveredVertex(graph.findVertexAt(worldPos));
                }
            }
        } else {
            graph.setDraggedVertex(-1);
        }
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        const auto& verts = graph.getVertices();
        std::vector<const char*> vNames;
        vNames.reserve(verts.size());
        for (const auto& v : verts) vNames.push_back(v.label.c_str());

        if (!verts.empty()) {
            fromComboIdx = std::clamp(fromComboIdx, 0, static_cast<int>(verts.size()) - 1);
            toComboIdx = std::clamp(toComboIdx, 0, static_cast<int>(verts.size()) - 1);
            delVertexIdx = std::clamp(delVertexIdx, 0, static_cast<int>(verts.size()) - 1);
            startNodeIdx = std::clamp(startNodeIdx, 0, static_cast<int>(verts.size()) - 1);
            targetNodeIdx = std::clamp(targetNodeIdx, 0, static_cast<int>(verts.size()) - 1);
        }

        if (slideMode) {
            int curStep = algoResult.steps.empty() ? 0 : static_cast<int>(algoStepIdx + 1);
            int totSteps = static_cast<int>(algoResult.steps.size());

            UIUtils::SlideOverlayCallbacks cb;
            cb.onFirst = [this]() {
                if (algoResult.steps.empty()) runSelectedAlgorithm(false);
                else { algoPlaying = false; goToAlgoStep(0); }
            };
            cb.onPrev = [this]() {
                if (!algoResult.steps.empty() && algoStepIdx > 0) { algoPlaying = false; goToAlgoStep(algoStepIdx - 1); }
            };
            cb.onNext = [this]() {
                if (algoResult.steps.empty()) runSelectedAlgorithm(false);
                else if (algoStepIdx + 1 < algoResult.steps.size()) { algoPlaying = false; goToAlgoStep(algoStepIdx + 1); }
            };
            cb.onLast = [this]() {
                if (algoResult.steps.empty()) runSelectedAlgorithm(false);
                if (!algoResult.steps.empty()) { algoPlaying = false; goToAlgoStep(algoResult.steps.size() - 1); }
            };
            cb.onJump = [this](int s) {
                if (!algoResult.steps.empty()) {
                    algoPlaying = false;
                    goToAlgoStep(static_cast<size_t>(std::max(0, s - 1)));
                }
            };
            cb.onTogglePlay = [this]() {
                if (algoResult.steps.empty()) {
                    runSelectedAlgorithm(true);
                } else {
                    if (algoStepIdx + 1 >= algoResult.steps.size()) algoStepIdx = 0;
                    algoPlaying = !algoPlaying;
                }
            };
            cb.onCenter = [this]() { camera.reset(); };
            cb.onExitSlide = [this]() {
                slideMode = false;
                camera.setDefaultCenter({660.f, 360.f}, true);
            };
            cb.onPreset = [this]() { runSelectedAlgorithm(false); };
            cb.onClear = [this]() { clearAlgoPlayback(); };
            cb.presetLabel = "Ejecutar";

            std::string title = GraphAlgorithms::algoDisplayName(static_cast<GraphAlgo>(selectedAlgo));
            UIUtils::renderSlideOverlayBar(title.c_str(), curStep, totSteps, algoPlaying, algoStatus, nullptr, 0, cb);
        } else {
            UIUtils::beginSidebar("Grafos y Algoritmos", 315.f);
            if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
                graph.clear();
                next_state = StateID::MainMenu;
            }
            UIUtils::renderSlideModeButton([this]() {
                if (algoResult.steps.empty()) runSelectedAlgorithm(false);
                slideMode = true;
                camera.setDefaultCenter({780.f, 360.f}, true);
            });
            ImGui::Separator();

            // --- Algorithm Execution Section ---
            ImGui::TextColored(ImVec4(0.35f, 0.92f, 0.72f, 1.0f), "Algoritmos de Grafos (13)");
            const char* algoNames[] = {
                "BFS (Anchura)",
                "DFS (Profundidad)",
                "Topologico: Kahn (BFS)",
                "Topologico: DFS Postorden Inv.",
                "Topologico Inverso (Postorden)",
                "MST: Kruskal (Union-Find)",
                "MST: Prim (Desde Origen)",
                "Camino Minimo: Dijkstra",
                "Camino Minimo: Bellman-Ford",
                "Camino Minimo: SPFA",
                "Camino Minimo: A* (2D)",
                "Floyd-Warshall (Todos Pares)",
                "Camino Minimo en DAG"
            };
            ImGui::SetNextItemWidth(-1.f);
            if (ImGui::Combo("##GraphAlgo", &selectedAlgo, algoNames, 13)) {
                clearAlgoPlayback();
            }

            GraphAlgo activeAlgo = static_cast<GraphAlgo>(selectedAlgo);
            if (!verts.empty()) {
                if (GraphAlgorithms::algoUsesStart(activeAlgo)) {
                    ImGui::Combo("Nodo Origen", &startNodeIdx, vNames.data(), static_cast<int>(vNames.size()));
                }
                if (GraphAlgorithms::algoUsesTarget(activeAlgo)) {
                    ImGui::Combo("Nodo Destino", &targetNodeIdx, vNames.data(), static_cast<int>(vNames.size()));
                }
            }

            if (UIUtils::successButton("Ejecutar Algoritmo")) {
                runSelectedAlgorithm(true);
            }

            float w3 = (ImGui::GetContentRegionAvail().x - 16.f) / 3.f;
            if (ImGui::Button("< Prev", ImVec2(w3, 0.f))) {
                if (!algoResult.steps.empty() && algoStepIdx > 0) {
                    algoPlaying = false;
                    goToAlgoStep(algoStepIdx - 1);
                }
            }
            ImGui::SameLine();
            if (ImGui::Button(algoPlaying ? "Pausa" : "Play", ImVec2(w3, 0.f))) {
                if (algoResult.steps.empty()) {
                    runSelectedAlgorithm(true);
                } else {
                    if (algoStepIdx + 1 >= algoResult.steps.size()) goToAlgoStep(0);
                    algoPlaying = !algoPlaying;
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Next >", ImVec2(w3, 0.f))) {
                if (algoResult.steps.empty()) {
                    runSelectedAlgorithm(false);
                } else if (algoStepIdx + 1 < algoResult.steps.size()) {
                    algoPlaying = false;
                    goToAlgoStep(algoStepIdx + 1);
                }
            }

            if (ImGui::Button("Limpiar Traza", ImVec2(-1, 0))) clearAlgoPlayback();
            ImGui::SliderFloat("Pasos/seg", &algoSpeed, 0.5f, 12.f, "%.1f/s");

            if (!algoResult.steps.empty()) {
                ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.38f, 1.0f),
                                   "Paso %zu / %zu", algoStepIdx + 1, algoResult.steps.size());
                const auto& curSt = algoResult.steps[algoStepIdx];
                if (!curSt.auxStructure.empty()) {
                    ImGui::TextWrapped("%s", curSt.auxStructure.c_str());
                }
                if (!curSt.metrics.empty()) {
                    ImGui::TextDisabled("%s", curSt.metrics.c_str());
                }
            }
            ImGui::TextWrapped("%s", algoStatus.c_str());

            ImGui::Separator();
            if (ImGui::CollapsingHeader("Edicion del Grafo (Vertices y Aristas)", ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::Checkbox("Grafo Dirigido (Flechas)", &graph.getDirectedRef())) clearAlgoPlayback();
                if (ImGui::Checkbox("Grafo Ponderado (Pesos)", &graph.getWeightedRef())) clearAlgoPlayback();
                ImGui::Checkbox("Mostrar Inspector (Adj / Traza)", &showAdjPanel);

                ImGui::InputTextWithHint("Vertice", "Auto (A, B, C...)", vertexLabelBuf, sizeof(vertexLabelBuf));
                if (ImGui::Button("Agregar Vertice", ImVec2(-1, 0))) {
                    float angle = static_cast<float>(verts.size()) * 0.7f;
                    sf::Vector2f spawn(780.f + 130.f * std::cos(angle), 360.f + 130.f * std::sin(angle));
                    graph.addVertex(trimmed(vertexLabelBuf), spawn);
                    vertexLabelBuf[0] = '\0';
                    clearAlgoPlayback();
                }

                if (!verts.empty()) {
                    ImGui::SetNextItemWidth(175.f);
                    ImGui::Combo("##DelVert", &delVertexIdx, vNames.data(), static_cast<int>(vNames.size()));
                    ImGui::SameLine();
                    if (UIUtils::dangerButton("Borrar", ImVec2(-1.f, 0.f))) {
                        graph.removeVertex(verts[static_cast<size_t>(delVertexIdx)].id);
                        clearAlgoPlayback();
                    }

                    ImGui::Combo("De", &fromComboIdx, vNames.data(), static_cast<int>(vNames.size()));
                    ImGui::Combo("A", &toComboIdx, vNames.data(), static_cast<int>(vNames.size()));
                    if (graph.isWeighted()) {
                        ImGui::InputInt("Peso", &edgeWeight);
                    }
                    float halfW = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
                    if (UIUtils::accentButton("Conectar", ImVec2(halfW, 0.f))) {
                        graph.addEdge(verts[static_cast<size_t>(fromComboIdx)].id,
                                      verts[static_cast<size_t>(toComboIdx)].id,
                                      edgeWeight);
                        clearAlgoPlayback();
                    }
                    ImGui::SameLine();
                    if (UIUtils::dangerButton("Desconectar", ImVec2(halfW, 0.f))) {
                        graph.removeEdge(verts[static_cast<size_t>(fromComboIdx)].id,
                                         verts[static_cast<size_t>(toComboIdx)].id);
                        clearAlgoPlayback();
                    }
                }

                float h2 = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
                if (ImGui::Button("Circulo", ImVec2(h2, 0.f))) graph.arrangeCircular({780.f, 360.f});
                ImGui::SameLine();
                if (ImGui::Button("Centrar", ImVec2(h2, 0.f))) camera.reset();
                if (UIUtils::dangerButton("Limpiar Grafo")) {
                    graph.clear();
                    clearAlgoPlayback();
                }
            }

            if (ImGui::CollapsingHeader("Ejemplos Didacticos (6 Presets)", ImGuiTreeNodeFlags_DefaultOpen)) {
                const char* presetNames[] = {
                    "Red Ponderada (Dijkstra/MST/BFS)",
                    "DAG Academico (Topologico/DAG SP)",
                    "Pesos Negativos Sin Ciclo (BF/SPFA)",
                    "Con Ciclo Negativo (Deteccion)",
                    "Dirigido con Ciclo (Det. Ciclo)",
                    "Grafo Completo K5 Ponderado"
                };
                ImGui::SetNextItemWidth(-1.f);
                ImGui::Combo("##GraphPreset", &presetIdx, presetNames, 6);
                if (UIUtils::accentButton("Cargar Ejemplo")) {
                    graph.loadPreset(presetIdx);
                    clearAlgoPlayback();
                }
            }

            UIUtils::renderColorPicker(graph.getVertexColor(), [this](sf::Color c) {
                graph.setVertexColor(c);
            }, "Color Base de Vertices");

            ImGui::Separator();
            auto leg = [](ImVec4 col, const char* txt) {
                ImGui::ColorButton(txt, col, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoPicker, ImVec2(12.f, 12.f));
                ImGui::SameLine(); ImGui::TextUnformatted(txt);
            };
            leg(ImVec4(0.08f, 0.69f, 0.76f, 1.f), "Origen");
            ImGui::SameLine(145.f);
            leg(ImVec4(0.70f, 0.28f, 0.78f, 1.f), "Destino");
            leg(ImVec4(0.92f, 0.36f, 0.20f, 1.f), "Actual");
            ImGui::SameLine(145.f);
            leg(ImVec4(0.90f, 0.64f, 0.09f, 1.f), "Frontera");
            leg(ImVec4(0.18f, 0.83f, 0.46f, 1.f), "Ruta / MST / Visitado");
            leg(ImVec4(0.86f, 0.19f, 0.19f, 1.f), "Ciclo / Rechazada");

            ImGui::Spacing();
            ImGui::TextDisabled("Click Izq: Arrastrar nodo | Der: Mover | Rueda: Zoom");
            ImGui::End();
        }

        if (showAdjPanel && next_state == StateID::None) {
            renderGraphInspectorWindow();
        }

        if (next_state != StateID::None) return next_state;

        if (algoPlaying && !algoResult.steps.empty()) {
            algoAccum += dt * algoSpeed;
            while (algoAccum >= 1.f && algoPlaying) {
                algoAccum -= 1.f;
                if (algoStepIdx + 1 < algoResult.steps.size()) {
                    goToAlgoStep(algoStepIdx + 1);
                } else {
                    algoPlaying = false;
                }
            }
        }

        graph.update(dt);
        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        graph.draw(window);
        window.setView(window.getDefaultView());
    }
};
