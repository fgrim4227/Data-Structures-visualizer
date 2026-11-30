#pragma once
#include "State.hpp"
#include "DynamicArray.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <queue>
#include <memory>
#include <string>

template <typename T>
class ArrayState : public State {
private:
    DynamicArray<T> arr;
    const sf::Font& font;
    int valueInput = 0;
    int indexInput = 0;
    char filenameBuffer[128] = "secuencia.txt";
    std::string fileStatus;
    float animSpeed = 1.0f;
    bool paused = false;

    std::queue<std::unique_ptr<VisualCommand>> commandQueue;
    CameraController camera;

public:
    ArrayState(const sf::Font& f) : font(f), arr(f), camera({640.f, 360.f}, {1280.f, 760.f}) {
        arr.setCommandQueue(&commandQueue);
    }

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles Arreglo");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) next_state = StateID::MainMenu;
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.25f, 0.85f, 0.72f, 1.0f), "Arreglo Dinamico");
        ImGui::Text("Size: %zu | Capacity: %zu", arr.getSize(), arr.getCapacity());
        ImGui::InputInt("Valor", &valueInput);
        ImGui::InputInt("Indice", &indexInput);

        if (UIUtils::successButton("Push Back")) arr.insert(static_cast<T>(valueInput));
        if (ImGui::Button("Insertar en Indice", ImVec2(-1, 0))) arr.insert_at(indexInput, static_cast<T>(valueInput));
        if (ImGui::Button("Buscar Valor", ImVec2(-1, 0))) arr.search(static_cast<T>(valueInput));
        if (ImGui::Button("Pop Back", ImVec2(-1, 0))) arr.pop_back();
        if (ImGui::Button("Borrar por Indice", ImVec2(-1, 0))) arr.remove_at(indexInput);
        if (ImGui::Button("Borrar por Valor", ImVec2(-1, 0))) arr.remove(static_cast<T>(valueInput));
        if (UIUtils::dangerButton("Limpiar")) arr.clear();

        UIUtils::renderPlaybackSection(animSpeed, paused, arr.getStatus(), arr.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderSequenceLoader<T>(filenameBuffer, sizeof(filenameBuffer), fileStatus, [this](T v) {
            arr.insert(v);
        });

        UIUtils::renderLegend(false);
        ImGui::End();

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        if (effectiveDt > 0.f && !commandQueue.empty()) {
            if (commandQueue.front()->execute(effectiveDt)) {
                commandQueue.pop();
            }
        }
        arr.update(effectiveDt);

        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        arr.draw(window);
        window.setView(window.getDefaultView());
    }
};
