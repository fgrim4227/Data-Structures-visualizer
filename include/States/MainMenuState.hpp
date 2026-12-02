/**
 * @file MainMenuState.hpp
 * @brief Main dashboard screen presenting navigation cards for all data structures and sorting algorithms.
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
 * Displays a two-column ImGui dashboard grouping non-linear structures, sorting
 * visualizers, and linear structures over a subtle background grid.
 */
class MainMenuState : public State {
private:
    sf::View bgView;

    /**
     * @brief Renders a styled two-line navigation card button with a custom accent color.
     * @param title Primary card heading.
     * @param subtitle Short description shown on the second line.
     * @param accentColor Base RGBA color tinted for idle, hovered, and active states.
     * @param width Card width in pixels.
     * @param height Card height in pixels.
     * @return True if the user clicked the card this frame.
     */
    bool structureCard(const char* title, const char* subtitle, ImVec4 accentColor, float width, float height = 56.f) {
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
    /** @brief Initializes the background view to the default window dimensions. */
    MainMenuState() {
        bgView.setSize({1280.f, 760.f});
        bgView.setCenter({640.f, 380.f});
    }

    /** @brief Updates the background view when the window is resized. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        if (const auto* resized = event.getIf<sf::Event::Resized>()) {
            bgView.setSize({static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)});
            bgView.setCenter({resized->size.x / 2.f, resized->size.y / 2.f});
        }
        return StateID::None;
    }

    /** @brief Builds the centered ImGui dashboard and returns the selected StateID. */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImVec2 panelSize(std::min(960.f, disp.x - 50.f), std::min(670.f, disp.y - 50.f));
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(panelSize, ImGuiCond_Always);

        ImGui::Begin("Data Structures Visualizer", nullptr,
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

        ImGui::SetWindowFontScale(1.45f);
        ImGui::TextColored(ImVec4(0.45f, 0.78f, 1.0f, 1.0f), "Visualizador Interactivo de Estructuras de Datos");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextDisabled("C++20 Templates (<int>, <double>, <string>)  |  Arbol de Expresiones  |  SFML 3 + ImGui");
        ImGui::Separator();
        ImGui::Spacing();

        float colWidth = (ImGui::GetContentRegionAvail().x - 24.f) * 0.5f;

        if (ImGui::BeginTable("DashboardCols", 2, ImGuiTableFlags_None)) {
            ImGui::TableSetupColumn("LeftCol", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableSetupColumn("RightCol", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableNextRow();

            // Left column: Trees + Sorting algorithms
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(ImVec4(0.65f, 0.85f, 1.0f, 1.0f), "ESTRUCTURAS NO LINEALES (ARBOLES)");
            ImGui::Spacing();

            if (structureCard("Binary Search Tree (BST)", "Insercion, busqueda, borrado por sucesor/predecesor", ImVec4(0.18f, 0.52f, 0.87f, 1.f), colWidth - 8.f))
                next_state = StateID::BSTVisualizer;
            if (structureCard("AVL Tree", "Auto-balanceado con alturas, BF y rotaciones simples/dobles", ImVec4(0.55f, 0.27f, 0.68f, 1.f), colWidth - 8.f))
                next_state = StateID::AVLVisualizer;
            if (structureCard("Treap (Tree + Heap)", "Claves + prioridades aleatorias, rotaciones y Split/Merge", ImVec4(0.83f, 0.33f, 0.00f, 1.f), colWidth - 8.f))
                next_state = StateID::TreapVisualizer;
            if (structureCard("BST en Arreglo (BST Array)", "Vista dual sincronizada: Arbol Binario + Memoria Contigua", ImVec4(0.15f, 0.68f, 0.38f, 1.f), colWidth - 8.f))
                next_state = StateID::BSTArrayVisualizer;

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.40f, 1.0f), "ALGORITMOS DE ORDENAMIENTO");
            ImGui::Spacing();

            if (structureCard("Visualizador de Ordenamiento (6 Algoritmos)",
                              "Bubble, Selection, Insertion, Merge, Quick y Heap Sort + Comparador AST",
                              ImVec4(0.88f, 0.65f, 0.12f, 1.f), colWidth - 8.f, 64.f))
                next_state = StateID::SortingVisualizer;

            ImGui::Spacing();
            ImGui::TextDisabled("Controles: Rueda = Zoom | Click Der = Mover | Explorador TXT/CSV/DOCX/PDF");

            // Right column: Linear structures
            ImGui::TableSetColumnIndex(1);
            ImGui::TextColored(ImVec4(0.65f, 0.95f, 0.82f, 1.0f), "ESTRUCTURAS LINEALES");
            ImGui::Spacing();

            if (structureCard("Arreglo Dinamico (Array)", "Memoria contigua, indices, size vs capacity y redimension", ImVec4(0.09f, 0.63f, 0.52f, 1.f), colWidth - 8.f))
                next_state = StateID::ArrayVisualizer;
            if (structureCard("Pila (Stack - LIFO)", "Contenedor vertical con Push, Pop, Peek e indicador TOP", ImVec4(0.75f, 0.22f, 0.17f, 1.f), colWidth - 8.f))
                next_state = StateID::StackVisualizer;
            if (structureCard("Cola (Queue - FIFO)", "Riel horizontal con Enqueue, Dequeue, FRONT y REAR", ImVec4(0.16f, 0.50f, 0.72f, 1.f), colWidth - 8.f))
                next_state = StateID::QueueVisualizer;
            if (structureCard("Lista Simplemente Enlazada", "Enlaces simples con flechas, HEAD y simbolo Tierra (NULL)", ImVec4(0.20f, 0.60f, 0.86f, 1.f), colWidth - 8.f))
                next_state = StateID::SingleLinkedListVisualizer;
            if (structureCard("Lista Doblemente Enlazada", "Enlaces bidireccionales next/prev, HEAD, TAIL y NULL", ImVec4(0.61f, 0.35f, 0.71f, 1.f), colWidth - 8.f))
                next_state = StateID::DoubleLinkedListVisualizer;
            if (structureCard("Lista Doblemente Enlazada Circular", "Anillo antihorario con nodo centinela CENT siempre visible", ImVec4(0.90f, 0.49f, 0.13f, 1.f), colWidth - 8.f))
                next_state = StateID::CircularDLLVisualizer;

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

    /** @brief Draws the background grid behind the ImGui dashboard. */
    void render(sf::RenderWindow& window) override {
        window.setView(bgView);
        DrawUtils::drawBackgroundGrid(window, bgView, 50.f);
        window.setView(window.getDefaultView());
    }
};