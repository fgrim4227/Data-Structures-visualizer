/**
 * @file BSTAState.hpp
 * @brief Interactive visualizer screen for the array-backed Binary Search Tree (BSTArray).
 */
#pragma once
#include "State.hpp"
#include "BSTArray.hpp"
#include "TypedStructureHolder.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the dual tree/contiguous-array BST visualizer and camera.
 *
 * Owns a TypedStructureHolder<BSTArray> (using 2i+1 / 2i+2 child indexing and dynamic
 * type promotion) and a CameraController. Exposes insertion, search, deletion, custom AST
 * comparators, spacing sliders, playback controls, and sequence loading.
 */
class BSTAState : public State {
private:
    TypedStructureHolder<BSTArray> holder;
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
    /** @brief Constructs the BSTArray screen with the shared font and initial camera framing. */
    explicit BSTAState(const sf::Font& f) : holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    /** @brief Forwards SFML input events to the pan/zoom camera controller. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    /**
     * @brief Builds the ImGui control sidebar and advances BSTArray animations.
     * @param dt Elapsed frame time in seconds.
     * @return Target StateID if navigating away, or StateID::None to stay.
     */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Controles BST Array");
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
        ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.52f, 1.0f), "BST en Arreglo");
        ImGui::TextDisabled("izq = 2i+1 | der = 2i+2");
        ImGui::InputText("Valor", valueInput, sizeof(valueInput));
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Insertar")) holder.insertToken(tok);
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) holder.searchToken(tok);
        if (ImGui::Button("Borrar", ImVec2(-1, 0))) holder.removeToken(tok);
        if (UIUtils::dangerButton("Limpiar")) holder.clear();

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Disposicion del Arbol");
        holder.visit([](auto& ds) {
            ImGui::SliderFloat("Espaciado X", &ds.getHSpacing(), 45.f, 170.f, "%.0f px");
            ImGui::SliderFloat("Espaciado Y", &ds.getVSpacing(), 60.f, 165.f, "%.0f px");
        });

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

    /** @brief Draws the background grid and synchronized tree/array views under the camera. */
    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        holder.draw(window);
        window.setView(window.getDefaultView());
    }
};