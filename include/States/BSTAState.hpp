#pragma once
#include "State.hpp"
#include "BSTArray.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <queue>
#include <memory>
#include <string>

template <typename T>
class BSTAState : public State {
private:
    BSTArray<T> tree;
    const sf::Font& font;
    int valueInput = 0;
    char filenameBuffer[128] = "secuencia.txt";
    std::string fileStatus;
    float animSpeed = 1.0f;
    bool paused = false;

    std::queue<std::unique_ptr<VisualCommand>> commandQueue;
    CameraController camera;

public:
    BSTAState(const sf::Font& f) : font(f), tree(f), camera({640.f, 360.f}, {1280.f, 760.f}) {
        tree.setCommandQueue(&commandQueue);
    }

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles BST Array");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) next_state = StateID::MainMenu;
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.52f, 1.0f), "BST en Arreglo");
        ImGui::TextDisabled("izq = 2i+1 | der = 2i+2");
        ImGui::InputInt("Valor", &valueInput);
        if (UIUtils::successButton("Insertar")) tree.insert(static_cast<T>(valueInput));
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) tree.search(static_cast<T>(valueInput));
        if (ImGui::Button("Borrar", ImVec2(-1, 0))) tree.remove(static_cast<T>(valueInput));
        if (UIUtils::dangerButton("Limpiar")) tree.clear();

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Disposicion del Arbol");
        ImGui::SliderFloat("Espaciado X", &tree.getHSpacing(), 45.f, 160.f, "%.0f px");
        ImGui::SliderFloat("Espaciado Y", &tree.getVSpacing(), 60.f, 160.f, "%.0f px");

        UIUtils::renderPlaybackSection(animSpeed, paused, tree.getStatus(), tree.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderSequenceLoader<T>(filenameBuffer, sizeof(filenameBuffer), fileStatus, [this](T v) {
            tree.insert(v);
        });

        UIUtils::renderLegend(false);
        ImGui::End();

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        if (effectiveDt > 0.f && !commandQueue.empty()) {
            if (commandQueue.front()->execute(effectiveDt)) {
                commandQueue.pop();
            }
        }
        tree.update(effectiveDt);

        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        tree.draw(window);
        window.setView(window.getDefaultView());
    }
};
