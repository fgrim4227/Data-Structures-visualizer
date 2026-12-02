/**
 * @file ArrayState.hpp
 * @brief Interactive visualizer screen for the contiguous DynamicArray structure.
 */
#pragma once
#include "State.hpp"
#include "DynamicArray.hpp"
#include "TypedStructureHolder.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the DynamicArray visualizer, sidebar controls, and camera.
 *
 * Owns a TypedStructureHolder<DynamicArray> and a CameraController. Displays live
 * size/capacity counters and exposes push_back, indexed insertion, search, pop_back,
 * indexed or value-based deletion, playback controls, and sequence loading.
 */
class ArrayState : public State {
private:
    TypedStructureHolder<DynamicArray> holder;
    char valueInput[64] = "";
    int indexInput = 0;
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
    /** @brief Constructs the DynamicArray screen with the shared font and initial camera framing. */
    explicit ArrayState(const sf::Font& f) : holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    /** @brief Forwards SFML input events to the pan/zoom camera controller. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    /**
     * @brief Builds the ImGui control sidebar and advances DynamicArray animations.
     * @param dt Elapsed frame time in seconds.
     * @return Target StateID if navigating away, or StateID::None to stay.
     */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles Arreglo");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            // Clear structure before returning so we do not touch state about to be destroyed.
            holder.clear();
            next_state = StateID::MainMenu;
        }
        ImGui::Separator();

        UIUtils::renderTypeSelector(holder.getType(), [this](DataType t) { holder.switchType(t); });
        ImGui::Separator();

        size_t sz = holder.visit([](const auto& ds) { return ds.getSize(); });
        size_t cap = holder.visit([](const auto& ds) { return ds.getCapacity(); });
        ImGui::TextColored(ImVec4(0.25f, 0.85f, 0.72f, 1.0f), "Arreglo Dinamico");
        ImGui::Text("Size: %zu | Capacity: %zu", sz, cap);
        ImGui::InputText("Valor", valueInput, sizeof(valueInput));
        ImGui::InputInt("Indice", &indexInput);
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Push Back")) holder.insertToken(tok);
        if (ImGui::Button("Insertar en Indice", ImVec2(-1, 0)) && !tok.empty()) {
            // Promote container type (int -> double -> string) if the token requires a wider type.
            holder.promoteForToken(tok);
            holder.visit([&](auto& ds) {
                using Concrete = std::decay_t<decltype(ds)>;
                if constexpr (std::is_same_v<Concrete, DynamicArray<int>>) { int v = 0; if (parseValue(tok, v)) ds.insert_at(indexInput, v); }
                else if constexpr (std::is_same_v<Concrete, DynamicArray<double>>) { double v = 0; if (parseValue(tok, v)) ds.insert_at(indexInput, v); }
                else { ds.insert_at(indexInput, tok); }
            });
        }
        if (ImGui::Button("Buscar Valor", ImVec2(-1, 0))) holder.searchToken(tok);
        if (ImGui::Button("Pop Back", ImVec2(-1, 0))) holder.visit([](auto& ds) { ds.pop_back(); });
        if (ImGui::Button("Borrar por Indice", ImVec2(-1, 0))) holder.visit([this](auto& ds) { ds.remove_at(indexInput); });
        if (ImGui::Button("Borrar por Valor", ImVec2(-1, 0))) holder.removeToken(tok);
        if (UIUtils::dangerButton("Limpiar")) holder.clear();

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

    /** @brief Draws the background grid and DynamicArray cells under the active camera view. */
    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        holder.draw(window);
        window.setView(window.getDefaultView());
    }
};