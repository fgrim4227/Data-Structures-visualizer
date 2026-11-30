#pragma once
#include "State.hpp"
#include "Queue.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <queue>
#include <memory>
#include <string>

template <typename T>
class QueueState : public State {
private:
    Queue<T> queue;
    const sf::Font& font;
    int valueInput = 0;
    char filenameBuffer[128] = "secuencia.txt";
    std::string fileStatus;
    float animSpeed = 1.0f;
    bool paused = false;

    std::queue<std::unique_ptr<VisualCommand>> commandQueue;
    CameraController camera;

public:
    QueueState(const sf::Font& f) : font(f), queue(f), camera({640.f, 360.f}, {1280.f, 760.f}) {
        queue.setCommandQueue(&commandQueue);
    }

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles Cola (FIFO)");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) next_state = StateID::MainMenu;
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.35f, 0.72f, 0.98f, 1.0f), "Cola (First-In, First-Out)");
        ImGui::Text("Elementos: %zu", queue.getSize());
        ImGui::InputInt("Valor", &valueInput);

        if (UIUtils::successButton("Enqueue (Encolar)")) queue.enqueue(static_cast<T>(valueInput));
        if (ImGui::Button("Dequeue (Desencolar)", ImVec2(-1, 0))) queue.dequeue();
        if (ImGui::Button("Peek (Ver FRONT)", ImVec2(-1, 0))) queue.peek();
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) queue.search(static_cast<T>(valueInput));
        if (UIUtils::dangerButton("Limpiar Cola")) queue.clear();

        UIUtils::renderPlaybackSection(animSpeed, paused, queue.getStatus(), queue.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderSequenceLoader<T>(filenameBuffer, sizeof(filenameBuffer), fileStatus, [this](T v) {
            queue.enqueue(v);
        });

        UIUtils::renderLegend(false);
        ImGui::End();

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        if (effectiveDt > 0.f && !commandQueue.empty()) {
            if (commandQueue.front()->execute(effectiveDt)) {
                commandQueue.pop();
            }
        }
        queue.update(effectiveDt);

        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        queue.draw(window);
        window.setView(window.getDefaultView());
    }
};
