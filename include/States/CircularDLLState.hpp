#pragma once
#include "State.hpp"
#include "CircularDoubleLinkedList.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <queue>
#include <memory>
#include <string>

template <typename T>
class CircularDLLState : public State {
private:
    CircularDoubleLinkedList<T> list;
    const sf::Font& font;
    int valueInput = 0;
    char filenameBuffer[128] = "secuencia.txt";
    std::string fileStatus;
    float animSpeed = 1.0f;
    bool paused = false;

    std::queue<std::unique_ptr<VisualCommand>> commandQueue;
    CameraController camera;

public:
    CircularDLLState(const sf::Font& f) : font(f), list(f), camera({640.f, 360.f}, {1280.f, 760.f}) {
        list.setCommandQueue(&commandQueue);
    }

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Lista Circular Doble");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) next_state = StateID::MainMenu;
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.98f, 0.68f, 0.30f, 1.0f), "Lista Circular Doble");
        ImGui::TextDisabled("Anillo antihorario con CENT");
        ImGui::InputInt("Valor", &valueInput);

        if (UIUtils::successButton("Push Back (Final)")) list.push_back(static_cast<T>(valueInput));
        if (ImGui::Button("Push Front (Inicio)", ImVec2(-1, 0))) list.push_front(static_cast<T>(valueInput));
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) list.search(static_cast<T>(valueInput));
        if (ImGui::Button("Pop Front", ImVec2(-1, 0))) list.pop_front();
        if (ImGui::Button("Pop Back", ImVec2(-1, 0))) list.pop_back();
        if (ImGui::Button("Borrar por Valor", ImVec2(-1, 0))) list.remove(static_cast<T>(valueInput));
        if (UIUtils::dangerButton("Limpiar Anillo")) list.clear();

        UIUtils::renderPlaybackSection(animSpeed, paused, list.getStatus(), list.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderSequenceLoader<T>(filenameBuffer, sizeof(filenameBuffer), fileStatus, [this](T v) {
            list.push_back(v);
        });

        UIUtils::renderLegend(false);
        ImGui::End();

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        if (effectiveDt > 0.f && !commandQueue.empty()) {
            if (commandQueue.front()->execute(effectiveDt)) {
                commandQueue.pop();
            }
        }
        list.update(effectiveDt);

        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        list.draw(window);
        window.setView(window.getDefaultView());
    }
};
