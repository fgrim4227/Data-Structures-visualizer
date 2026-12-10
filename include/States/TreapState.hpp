/**
 * @file TreapState.hpp
 * @brief Interactive visualizer screen for the randomized Treap with Slide Mode, color picker, and presets.
 */
#pragma once
#include "State.hpp"
#include "Treap.hpp"
#include "TypedStructureHolder.hpp"
#include "SlideController.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include "Presets.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the Treap visualizer, sidebar controls, Slide Mode, and camera.
 */
class TreapState : public State {
private:
    const sf::Font& font;
    TypedStructureHolder<Treap> holder;
    SlideController<Treap> slide;
    char valueInput[64] = "";
    char compExprBuf[128] = "a < b";
    std::string compStatus = "AST valido: (a < b)";
    bool compValid = true;
    std::string fileStatus;
    int selectedPreset = 0;
    float animSpeed = 1.0f;
    bool paused = false;
    CameraController camera;

    static std::string trimmed(const char* s) {
        std::string str(s);
        size_t a = str.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) return "";
        size_t b = str.find_last_not_of(" \t\r\n");
        return str.substr(a, b - a + 1);
    }

    void loadDidacticPreset(const DidacticPreset& preset) {
        auto runPreset = [preset](TypedStructureHolder<Treap>& h) {
            h.clear();
            for (const auto& tok : preset.tokens) h.insertToken(tok);
        };
        if (slide.isActive()) {
            holder.clear();
            slide.resetBaseFromCurrent(holder);
            slide.recordAndRun(holder, font, runPreset);
        } else {
            runPreset(holder);
        }
    }

public:
    explicit TreapState(const sf::Font& f) : font(f), holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        if (slide.isActive() && !ImGui::GetIO().WantTextInput) {
            if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
                if (kp->code == sf::Keyboard::Key::Right || kp->code == sf::Keyboard::Key::Space) {
                    slide.nextStep(holder);
                } else if (kp->code == sf::Keyboard::Key::Left) {
                    slide.prevStep(holder);
                } else if (kp->code == sf::Keyboard::Key::Escape) {
                    slide.exit(holder);
                    camera.setDefaultCenter({660.f, 360.f}, true);
                }
            }
        }
        return StateID::None;
    }

    StateID update(float dt) override {
        StateID next_state = StateID::None;

        if (slide.isActive()) {
            UIUtils::SlideOverlayCallbacks cb;
            cb.onFirst = [this]() { slide.jumpToStep(holder, 0); };
            cb.onPrev = [this]() { slide.prevStep(holder); };
            cb.onNext = [this]() { slide.nextStep(holder); };
            cb.onLast = [this]() { slide.jumpToStep(holder, slide.getTotalSteps()); };
            cb.onJump = [this](int s) { slide.jumpToStep(holder, s); };
            cb.onTogglePlay = [this]() { slide.toggleAutoPlay(); };
            cb.onCenter = [this]() { camera.reset(); };
            cb.onExitSlide = [this]() {
                slide.exit(holder);
                camera.setDefaultCenter({660.f, 360.f}, true);
            };
            cb.onInsert = [this](const std::string& tok) {
                if (!tok.empty()) slide.recordAndRun(holder, font, [tok](auto& h) { h.insertToken(tok); });
            };
            cb.onSearch = [this](const std::string& tok) {
                if (!tok.empty()) slide.recordAndRun(holder, font, [tok](auto& h) { h.searchToken(tok); });
            };
            cb.onRemove = [this](const std::string& tok) {
                if (!tok.empty()) slide.recordAndRun(holder, font, [tok](auto& h) { h.removeToken(tok); });
            };
            cb.onPreset = [this]() {
                auto list = Presets::treapPresets();
                if (!list.empty()) loadDidacticPreset(list[selectedPreset % list.size()]);
            };
            cb.onClear = [this]() {
                holder.clear();
                slide.resetBaseFromCurrent(holder);
            };

            UIUtils::renderSlideOverlayBar("Treap (Tree + Max-Heap)",
                                           slide.getCurrentStep(), slide.getTotalSteps(),
                                           slide.isAutoPlaying(), holder.getStatus(),
                                           valueInput, sizeof(valueInput), cb);

            slide.updateAutoPlay(dt, animSpeed, holder);
            holder.step(dt * animSpeed);
            return StateID::None;
        }

        UIUtils::beginSidebar("Controles Treap");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            holder.clear();
            next_state = StateID::MainMenu;
        }
        UIUtils::renderSlideModeButton([this]() {
            slide.enter(holder);
            camera.setDefaultCenter({780.f, 360.f}, true);
        });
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

        UIUtils::renderColorPicker(holder.getNodeColor(), [this](sf::Color c) {
            holder.setNodeColor(c);
            slide.updateBaseColor(c);
        });

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Disposicion del Arbol");
        holder.visit([](auto& ds) {
            ImGui::SliderFloat("Espaciado X", &ds.getHSpacing(), 55.f, 180.f, "%.0f px");
            ImGui::SliderFloat("Espaciado Y", &ds.getVSpacing(), 65.f, 180.f, "%.0f px");
        });

        UIUtils::renderPresetsSection(Presets::treapPresets(), selectedPreset,
            [this](const DidacticPreset& p) { loadDidacticPreset(p); });

        UIUtils::renderPlaybackSection(animSpeed, paused, holder.getStatus(), holder.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderFileLoaderSection(fileStatus,
            [this]() { holder.insertRandom(5); fileStatus = "5 valores aleatorios encolados"; },
            [this](const RawSequenceResult& res) { holder.loadRawSequence(res); });

        UIUtils::renderLegend(true);
        ImGui::End();

        if (next_state != StateID::None) return next_state;

        float effectiveDt = paused ? 0.f : (dt * animSpeed);
        holder.step(effectiveDt);
        return next_state;
    }

    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());
        holder.draw(window);
        window.setView(window.getDefaultView());
    }
};
