/**
 * @file QueueState.hpp
 * @brief Interactive visualizer screen for the FIFO Queue structure.
 */
#pragma once
#include "State.hpp"
#include "Queue.hpp"
#include "TypedStructureHolder.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the horizontal FIFO Queue visualizer, sidebar controls, and camera.
 *
 * Owns a TypedStructureHolder<Queue> for dynamic int/double/string type promotion and a
 * CameraController. Exposes Enqueue, Dequeue, Peek, Search, Clear, playback controls,
 * and sequence loading.
 */
class QueueState : public State {
private:
    TypedStructureHolder<Queue> holder;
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
    /** @brief Constructs the Queue screen with the shared font and initial camera framing. */
    explicit QueueState(const sf::Font& f) : holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    /** @brief Forwards SFML input events to the pan/zoom camera controller. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    /**
     * @brief Builds the ImGui control sidebar and advances Queue animations.
     * @param dt Elapsed frame time in seconds.
     * @return Target StateID if navigating away, or StateID::None to stay.
     */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles Cola (FIFO)");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            // Clear structure before returning so we do not touch state about to be destroyed.
            holder.clear();
            next_state = StateID::MainMenu;
        }
        ImGui::Separator();

        UIUtils::renderTypeSelector(holder.getType(), [this](DataType t) { holder.switchType(t); });
        ImGui::Separator();

        size_t sz = holder.visit([](const auto& ds) { return ds.getSize(); });
        ImGui::TextColored(ImVec4(0.35f, 0.72f, 0.98f, 1.0f), "Cola (First-In, First-Out)");
        ImGui::Text("Elementos: %zu", sz);
        ImGui::InputText("Valor", valueInput, sizeof(valueInput));
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Enqueue (Encolar)")) holder.insertToken(tok);
        if (ImGui::Button("Dequeue (Desencolar)", ImVec2(-1, 0))) holder.visit([](auto& ds) { ds.dequeue(); });
        if (ImGui::Button("Peek (Ver FRONT)", ImVec2(-1, 0))) holder.visit([](auto& ds) { ds.peek(); });
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) holder.searchToken(tok);
        if (UIUtils::dangerButton("Limpiar Cola")) holder.clear();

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

    /** @brief Draws the background grid and Queue track under the active camera view. */
    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        holder.draw(window);
        window.setView(window.getDefaultView());
    }
};