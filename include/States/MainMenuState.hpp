/**
 * @file MainMenuState.hpp
 * @brief Main dashboard screen presenting navigation cards for all 14 data structures and algorithm visualizers.
 */
#pragma once
#include "State.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <algorithm>
#include <string>

/**
 * @brief Application entry screen following the State pattern.
 *
 * Displays a three-column ImGui dashboard grouping trees/heaps, linear
 * structures, and hash/graphs/sorting over a subtle background grid.
 */
class MainMenuState : public State {
private:
    sf::View bgView;

    /**
     * @brief Renders a styled two-line navigation card button with a custom accent color.
     */
    bool structureCard(const char* title, const char* subtitle, ImVec4 accentColor, float width, float height = 54.f) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(accentColor.x * 0.45f, accentColor.y * 0.45f, accentColor.z * 0.45f, 0.90f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(accentColor.x * 0.68f, accentColor.y * 0.68f, accentColor.z * 0.68f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(accentColor.x * 0.35f, accentColor.y * 0.35f, accentColor.z * 0.35f, 1.00f));
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.05f, 0.5f));

        std::string label = std::string(title) + "\n" + subtitle;
        bool clicked = ImGui::Button(label.c_str(), ImVec2(width, height));

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        return clicked;
    }

public:
    MainMenuState() {
        bgView.setSize({1280.f, 760.f});
        bgView.setCenter({640.f, 380.f});
    }

    StateID handleEvents(sf::RenderWindow& /*window*/, const sf::Event& event) override {
        if (const auto* resized = event.getIf<sf::Event::Resized>()) {
            bgView.setSize({static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)});
            bgView.setCenter({resized->size.x / 2.f, resized->size.y / 2.f});
        }
        return StateID::None;
    }

    StateID update(float /*dt*/) override {
        StateID next_state = StateID::None;

        ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImVec2 panelSize(std::min(1140.f, disp.x - 40.f), std::min(685.f, disp.y - 40.f));
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(panelSize, ImGuiCond_Always);

        ImGui::Begin("Data Structures Visualizer", nullptr,
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

        ImGui::SetWindowFontScale(1.42f);
        ImGui::TextColored(ImVec4(0.45f, 0.78f, 1.0f, 1.0f), "Visualizador Interactivo de Estructuras de Datos v3.0");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextDisabled("Reingold-Tilford | Modo Slide (Prev/Next) | Hash Dinamico | 13 Algoritmos de Grafos | Templates C++20");
        ImGui::Separator();
        ImGui::Spacing();

        float colWidth = (ImGui::GetContentRegionAvail().x - 32.f) / 3.f;

        if (ImGui::BeginTable("DashboardCols3", 3, ImGuiTableFlags_None)) {
            ImGui::TableSetupColumn("TreesCol", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableSetupColumn("LinearCol", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableSetupColumn("AdvCol", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableNextRow();

            // Column 1: Trees & Heaps
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(ImVec4(0.65f, 0.85f, 1.0f, 1.0f), "ARBOLES Y HEAPS");
            ImGui::Spacing();

            if (structureCard("Binary Search Tree (BST)", "Reingold-Tilford, sucesor/predecesor", ImVec4(0.18f, 0.52f, 0.87f, 1.f), colWidth - 6.f))
                next_state = StateID::BSTVisualizer;
            if (structureCard("AVL Tree", "Auto-balanceo h/bf y rotaciones LL/RR/LR/RL", ImVec4(0.55f, 0.27f, 0.68f, 1.f), colWidth - 6.f))
                next_state = StateID::AVLVisualizer;
            if (structureCard("Treap (Tree + Heap)", "Prioridades aleatorias y Split/Merge", ImVec4(0.83f, 0.33f, 0.00f, 1.f), colWidth - 6.f))
                next_state = StateID::TreapVisualizer;
            if (structureCard("BST en Arreglo (2i+1 / 2i+2)", "Vista dual sincronizada Arbol + Memoria", ImVec4(0.15f, 0.68f, 0.38f, 1.f), colWidth - 6.f))
                next_state = StateID::BSTArrayVisualizer;
            if (structureCard("Binary Heap (Min / Max)", "Sift-Up / Sift-Down + intercambio dual", ImVec4(0.10f, 0.65f, 0.55f, 1.f), colWidth - 6.f))
                next_state = StateID::HeapVisualizer;

            // Column 2: Linear structures
            ImGui::TableSetColumnIndex(1);
            ImGui::TextColored(ImVec4(0.65f, 0.95f, 0.82f, 1.0f), "ESTRUCTURAS LINEALES");
            ImGui::Spacing();

            if (structureCard("Arreglo Dinamico (Array)", "Indices, size/capacity y crecimiento 2x", ImVec4(0.09f, 0.63f, 0.52f, 1.f), colWidth - 6.f))
                next_state = StateID::ArrayVisualizer;
            if (structureCard("Pila (Stack - LIFO)", "Contenedor vertical con Push, Pop y TOP", ImVec4(0.75f, 0.22f, 0.17f, 1.f), colWidth - 6.f))
                next_state = StateID::StackVisualizer;
            if (structureCard("Cola (Queue - FIFO)", "Riel horizontal con FRONT y REAR", ImVec4(0.16f, 0.50f, 0.72f, 1.f), colWidth - 6.f))
                next_state = StateID::QueueVisualizer;
            if (structureCard("Lista Simplemente Enlazada", "Enlaces simples, HEAD y Tierra (NULL)", ImVec4(0.20f, 0.60f, 0.86f, 1.f), colWidth - 6.f))
                next_state = StateID::SingleLinkedListVisualizer;
            if (structureCard("Lista Doblemente Enlazada", "Enlaces next/prev, HEAD, TAIL y NULL", ImVec4(0.61f, 0.35f, 0.71f, 1.f), colWidth - 6.f))
                next_state = StateID::DoubleLinkedListVisualizer;
            if (structureCard("Lista Circular Doble", "Anillo antihorario con centinela CENT", ImVec4(0.90f, 0.49f, 0.13f, 1.f), colWidth - 6.f))
                next_state = StateID::CircularDLLVisualizer;

            // Column 3: Hash Table, Graphs & Sorting
            ImGui::TableSetColumnIndex(2);
            ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.40f, 1.0f), "HASH, GRAFOS Y ORDENAMIENTO");
            ImGui::Spacing();

            if (structureCard("Tabla Hash Dinamica (5 Modos)",
                              "Redimension Auto (>=70% duplica / <=20% reduce), Listas, BST, Sondeo",
                              ImVec4(0.22f, 0.56f, 0.86f, 1.f), colWidth - 6.f, 64.f))
                next_state = StateID::HashTableVisualizer;

            if (structureCard("Grafos y Algoritmos (13)",
                              "BFS, DFS, Topo (Kahn/DFS/Inv), Prim, Kruskal, Dijkstra, BF, SPFA, A*, Floyd",
                              ImVec4(0.28f, 0.68f, 0.48f, 1.f), colWidth - 6.f, 64.f))
                next_state = StateID::GraphVisualizer;

            if (structureCard("Ordenamiento (6 Algoritmos)",
                              "Bubble, Selection, Insertion, Merge, Quick y Heap Sort",
                              ImVec4(0.88f, 0.65f, 0.12f, 1.f), colWidth - 6.f, 64.f))
                next_state = StateID::SortingVisualizer;

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextWrapped("Cada estructura incluye selector de color, presets de peor caso, carga de archivos (TXT/CSV/DOCX/PDF) y Modo Presentacion (Slide) con Prev/Next.");

            ImGui::EndTable();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (UIUtils::dangerButton("Salir de la Aplicacion", ImVec2(220.f, 32.f))) {
            next_state = StateID::Exit;
        }

        ImGui::End();
        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(bgView);
        DrawUtils::drawBackgroundGrid(window, bgView, 50.f);
        window.setView(window.getDefaultView());
    }
};
