#pragma once
#include "State.hpp"
#include "DrawUtils.hpp"
#include <imgui.h>

class MainMenuState : public State {
private:
    sf::View bgView;

    bool structureCard(const char* title, const char* subtitle, ImVec4 accentColor, float width) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(accentColor.x * 0.45f, accentColor.y * 0.45f, accentColor.z * 0.45f, 0.90f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(accentColor.x * 0.68f, accentColor.y * 0.68f, accentColor.z * 0.68f, 1.00f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(accentColor.x * 0.35f, accentColor.y * 0.35f, accentColor.z * 0.35f, 1.00f));
        ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.05f, 0.5f));

        std::string label = std::string(title) + "\n" + subtitle;
        bool clicked = ImGui::Button(label.c_str(), ImVec2(width, 58.f));

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
        return clicked;
    }

public:
    MainMenuState() {
        bgView.setSize({1280.f, 760.f});
        bgView.setCenter({640.f, 380.f});
    }

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        if (const auto* resized = event.getIf<sf::Event::Resized>()) {
            bgView.setSize({static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)});
            bgView.setCenter({resized->size.x / 2.f, resized->size.y / 2.f});
        }
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        // Barra superior clásica siempre disponible
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("Arboles")) {
                if (ImGui::MenuItem("Binary Search Tree (BST)")) next_state = StateID::BSTVisualizer;
                if (ImGui::MenuItem("AVL Tree (Auto-Balanceado)")) next_state = StateID::AVLVisualizer;
                if (ImGui::MenuItem("Treap (Key + Priority)")) next_state = StateID::TreapVisualizer;
                if (ImGui::MenuItem("BST Array (Arbol en Arreglo)")) next_state = StateID::BSTArrayVisualizer;
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Estructuras Lineales")) {
                if (ImGui::MenuItem("Arreglo Dinamico")) next_state = StateID::ArrayVisualizer;
                if (ImGui::MenuItem("Pila (Stack LIFO)")) next_state = StateID::StackVisualizer;
                if (ImGui::MenuItem("Cola (Queue FIFO)")) next_state = StateID::QueueVisualizer;
                ImGui::Separator();
                if (ImGui::MenuItem("Lista Simplemente Enlazada")) next_state = StateID::SingleLinkedListVisualizer;
                if (ImGui::MenuItem("Lista Doblemente Enlazada")) next_state = StateID::DoubleLinkedListVisualizer;
                if (ImGui::MenuItem("Lista Doble Circular")) next_state = StateID::CircularDLLVisualizer;
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Aplicacion")) {
                if (ImGui::MenuItem("Salir")) next_state = StateID::Exit;
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        // Dashboard central interactivo
        ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImVec2 panelSize(std::min(920.f, disp.x - 60.f), std::min(620.f, disp.y - 80.f));
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.5f + 12.f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(panelSize, ImGuiCond_Always);

        ImGui::Begin("Data Structures Visualizer", nullptr,
                     ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

        ImGui::SetWindowFontScale(1.45f);
        ImGui::TextColored(ImVec4(0.45f, 0.78f, 1.0f, 1.0f), "Visualizador Interactivo de Estructuras de Datos");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::TextDisabled("C++20  |  SFML 3  |  ImGui  |  State Pattern + Command Queue + Smooth Tweens");
        ImGui::Separator();
        ImGui::Spacing();

        float colWidth = (ImGui::GetContentRegionAvail().x - 24.f) * 0.5f;

        if (ImGui::BeginTable("DashboardCols", 2, ImGuiTableFlags_None)) {
            ImGui::TableSetupColumn("Trees", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableSetupColumn("Linear", ImGuiTableColumnFlags_WidthFixed, colWidth);
            ImGui::TableNextRow();

            // Columna Izquierda: Árboles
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
            ImGui::TextColored(ImVec4(0.75f, 0.82f, 0.92f, 1.0f), "Controles Rapidos:");
            ImGui::BulletText("Rueda del Mouse: Zoom suave");
            ImGui::BulletText("Click Derecho + Arrastrar: Mover lienzo");
            ImGui::BulletText("Velocidad / Pausa y carga masiva desde TXT");

            // Columna Derecha: Estructuras Lineales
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

        ImGui::End();
        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(bgView);
        DrawUtils::drawBackgroundGrid(window, bgView, 50.f);
        window.setView(window.getDefaultView());
    }
};
