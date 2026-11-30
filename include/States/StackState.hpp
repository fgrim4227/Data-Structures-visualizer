#pragma once
#include "State.hpp"
#include "Stack.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <queue>
#include <memory>
#include <string>

template <typename T>
class StackState : public State {
private:
    Stack<T> stack;
    const sf::Font& font;
    int valueInput = 0;
    char filenameBuffer[128] = "secuencia.txt";
    std::string fileStatus;
    float animSpeed = 1.0f;
    bool paused = false;

    std::queue<std::unique_ptr<VisualCommand>> commandQueue;
    CameraController camera;

public:
    StackState(const sf::Font& f) : font(f), stack(f), camera({640.f, 360.f}, {1280.f, 760.f}) {
        stack.setCommandQueue(&commandQueue);
    }

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles Pila (LIFO)");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) next_state = StateID::MainMenu;
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.95f, 0.42f, 0.38f, 1.0f), "Pila (Last-In, First-Out)");
        ImGui::Text("Elementos: %zu", stack.getSize());
        ImGui::InputInt("Valor", &valueInput);

        if (UIUtils::successButton("Push (Apilar)")) stack.push(static_cast<T>(valueInput));
        if (ImGui::Button("Pop (Desapilar)", ImVec2(-1, 0))) stack.pop();
        if (ImGui::Button("Peek (Ver TOP)", ImVec2(-1, 0))) stack.peek();
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) stack.search(static_cast<T>(valueInput));
        if (UIUtils::dangerButton("Limpiar Pila")) stack.clear();

        UIUtils::renderPlaybackSection(animSpeed, paused, stack.getStatus(), stack.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderSequenceLoader<T>(filenameBuffer, sizeof(filenameBuffer), fileStatus, [this](T v) {
            stack.push(v);
        });

        UIUtils::renderLegend(false);
        ImGui::End();

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        if (effectiveDt > 0.f && !commandQueue.empty()) {
            if (commandQueue.front()->execute(effectiveDt)) {
                commandQueue.pop();
            }
        }
        stack.update(effectiveDt);

        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        stack.draw(window);
        window.setView(window.getDefaultView());
    }
};
