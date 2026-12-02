/**
 * @file TreapState.hpp
 * @brief Interactive visualizer screen for the randomized Treap (BST + Max-Heap).
 */
#pragma once
#include "State.hpp"
#include "Treap.hpp"
#include "TypedStructureHolder.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the Treap visualizer, sidebar controls, and camera.
 *
 * Owns a TypedStructureHolder<Treap> (supporting int/double/string promotion and custom
 * AST comparators) and a CameraController. Exposes insertion, search, both standard
 * rotation-based deletion and merge/split deletion, layout spacing, and sequence loading.
 */
class TreapState : public State {
private:
    TypedStructureHolder<Treap> holder;
    char valueInput[64] = "";
    char compExprBuf[128] = "a < b";
    std::string compStatus = "AST valido: (a < b)";
    bool compValid = true;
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
    /** @brief Constructs the Treap screen with the shared font and initial camera framing. */
    explicit TreapState(const sf::Font& f) : holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    /** @brief Forwards SFML input events to the pan/zoom camera controller. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    /**
     * @brief Builds the ImGui control sidebar and advances Treap animations.
     * @param dt Elapsed frame time in seconds.
     * @return Target StateID if navigating away, or StateID::None to stay.
     */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles Treap");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            // Clear structure before returning so we do not touch state about to be destroyed.
            holder.clear();
            next_state = StateID::MainMenu;
        }
        ImGui::Separator();

        UIUtils::renderTypeSelector(holder.getType(), [this](DataType t) { holder.switchType(t); });
        UIUtils::renderComparatorEditor(compExprBuf, sizeof(compExprBuf), compStatus, compValid,
            [this](const std::string& expr) { holder.applyComparator(expr, compStatus, compValid); });

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.95f, 0.56f, 0.25f, 1.0f), "Treap (Key + Priority)");
        ImGui::InputText("Valor", valueInput, sizeof(valueInput));
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Insertar")) holder.insertToken(tok);
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) holder.searchToken(tok);
        if (ImGui::Button("Borrar (Tradicional)", ImVec2(-1, 0)) && !tok.empty()) {
            // Dispatch rotation-to-leaf deletion to the currently active concrete Treap<T>.
            holder.visit([&](auto& ds) {
                using Concrete = std::decay_t<decltype(ds)>;
                if constexpr (std::is_same_v<Concrete, Treap<int>>) { int v = 0; if (parseValue(tok, v)) ds.remove_standard(v); }
                else if constexpr (std::is_same_v<Concrete, Treap<double>>) { double v = 0; if (parseValue(tok, v)) ds.remove_standard(v); }
                else { ds.remove_standard(tok); }
            });
        }
        if (ImGui::Button("Borrar (Merge/Split)", ImVec2(-1, 0)) && !tok.empty()) {
            holder.visit([&](auto& ds) {
                using Concrete = std::decay_t<decltype(ds)>;
                if constexpr (std::is_same_v<Concrete, Treap<int>>) { int v = 0; if (parseValue(tok, v)) ds.remove_merge_split(v); }
                else if constexpr (std::is_same_v<Concrete, Treap<double>>) { double v = 0; if (parseValue(tok, v)) ds.remove_merge_split(v); }
                else { ds.remove_merge_split(tok); }
            });
        }
        if (UIUtils::dangerButton("Limpiar Treap")) holder.clear();

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Disposicion del Arbol");
        holder.visit([](auto& ds) {
            ImGui::SliderFloat("Espaciado X", &ds.getHSpacing(), 55.f, 180.f, "%.0f px");
            ImGui::SliderFloat("Espaciado Y", &ds.getVSpacing(), 65.f, 180.f, "%.0f px");
        });

        UIUtils::renderPlaybackSection(animSpeed, paused, holder.getStatus(), holder.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderFileLoaderSection(fileStatus,
            [this]() { holder.insertRandom(5); fileStatus = "5 valores aleatorios encolados"; },
            [this](const RawSequenceResult& res) { holder.loadRawSequence(res); });

        UIUtils::renderLegend(true);
        ImGui::End();

        // Skip stepping when transitioning out of this state.
        if (next_state != StateID::None) return next_state;

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        holder.step(effectiveDt);
        return next_state;
    }

    /** @brief Draws the background grid and Treap scene under the active camera view. */
    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        holder.draw(window);
        window.setView(window.getDefaultView());
    }
};