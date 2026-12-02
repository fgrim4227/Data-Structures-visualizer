/**
 * @file CircularDLLState.hpp
 * @brief Interactive visualizer screen for the Circular Doubly Linked List with sentinel node.
 */
#pragma once
#include "State.hpp"
#include "CircularDoubleLinkedList.hpp"
#include "TypedStructureHolder.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the circular doubly linked list visualizer, sidebar, and camera.
 *
 * Owns a TypedStructureHolder<CircularDoubleLinkedList> for dynamic int/double/string
 * promotion and a CameraController. Exposes push_back, push_front, search, pop_front,
 * pop_back, value-based removal, playback controls, and sequence loading.
 */
class CircularDLLState : public State {
private:
    TypedStructureHolder<CircularDoubleLinkedList> holder;
    char valueInput[64] = "";
    std::string fileStatus;
    float animSpeed = 1.0f;
    bool paused = false;
    CameraController camera;

    /** @brief Returns a copy of @p s with leading and trailing ASCII whitespace removed. */
    static std::string trimmed(const char* s) {
        std::string str(s);
        size_t a = str.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = str.find_last_not_of(" \t\r\n");
        return str.substr(a, b - a + 1);
    }

public:
    /** @brief Constructs the Circular Doubly Linked List screen with the shared font and camera. */
    explicit CircularDLLState(const sf::Font& f) : holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    /** @brief Forwards SFML input events to the pan/zoom camera controller. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    /**
     * @brief Builds the ImGui control sidebar and advances ring animations.
     * @param dt Elapsed frame time in seconds.
     * @return Target StateID if navigating away, or StateID::None to stay.
     */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Lista Circular Doble");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            // Clear structure before returning so we do not touch state about to be destroyed.
            holder.clear();
            next_state = StateID::MainMenu;
        }
        ImGui::Separator();

        UIUtils::renderTypeSelector(holder.getType(), [this](DataType t) { holder.switchType(t); });
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.98f, 0.68f, 0.30f, 1.0f), "Lista Circular Doble");
        ImGui::TextDisabled("Anillo antihorario con CENT");
        ImGui::InputText("Valor", valueInput, sizeof(valueInput));
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Push Back (Final)")) holder.insertToken(tok);
        if (ImGui::Button("Push Front (Inicio)", ImVec2(-1, 0)) && !tok.empty()) {
            // Promote container type if the token requires a wider DataType.
            holder.promoteForToken(tok);
            holder.visit([&](auto& ds) {
                using Concrete = std::decay_t<decltype(ds)>;
                if constexpr (std::is_same_v<Concrete, CircularDoubleLinkedList<int>>) { int v = 0; if (parseValue(tok, v)) ds.push_front(v); }
                else if constexpr (std::is_same_v<Concrete, CircularDoubleLinkedList<double>>) { double v = 0; if (parseValue(tok, v)) ds.push_front(v); }
                else { ds.push_front(tok); }
            });
        }
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) holder.searchToken(tok);
        if (ImGui::Button("Pop Front", ImVec2(-1, 0))) holder.visit([](auto& ds) { ds.pop_front(); });
        if (ImGui::Button("Pop Back", ImVec2(-1, 0))) holder.visit([](auto& ds) { ds.pop_back(); });
        if (ImGui::Button("Borrar por Valor", ImVec2(-1, 0))) holder.removeToken(tok);
        if (UIUtils::dangerButton("Limpiar Anillo")) holder.clear();

        UIUtils::renderPlaybackSection(animSpeed, paused, holder.getStatus(), holder.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderFileLoaderSection(fileStatus,
            [this]() { holder.insertRandom(5); fileStatus = "5 valores aleatorios encolados"; },
            [this](const RawSequenceResult& res) { holder.loadRawSequence(res); });

        UIUtils::renderLegend(false);
        ImGui::End();

        // Skip stepping when transitioning out of this state.
        if (next_state != StateID::None) return next_state;

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        holder.step(effectiveDt);
        return next_state;
    }

    /** @brief Draws the background grid and circular ring under the active camera view. */
    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        holder.draw(window);
        window.setView(window.getDefaultView());
    }
};