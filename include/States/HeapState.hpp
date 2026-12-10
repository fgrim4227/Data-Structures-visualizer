/**
 * @file HeapState.hpp
 * @brief Interactive visualizer screen for Min-Heap / Max-Heap with Slide Mode and presets.
 */
#pragma once
#include "State.hpp"
#include "BinaryHeap.hpp"
#include "TypedStructureHolder.hpp"
#include "SlideController.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include "Presets.hpp"
#include <imgui.h>
#include <string>

/**
 * @brief UI state managing the BinaryHeap visualizer, Min/Max toggle, Slide Mode, and camera.
 */
class HeapState : public State {
private:
    const sf::Font& font;
    TypedStructureHolder<BinaryHeap> holder;
    SlideController<BinaryHeap> slide;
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

    void toggleMinMax(bool minMode) {
        slide.recordAndRun(holder, font, [minMode](TypedStructureHolder<BinaryHeap>& h) {
            h.visit([minMode](auto& ds) { ds.setMinHeap(minMode); });
        });
    }

    void loadDidacticPreset(const DidacticPreset& preset) {
        auto runPreset = [preset](TypedStructureHolder<BinaryHeap>& h) {
            h.clear();
            bool wantMax = (preset.name.find("Max-Heap") != std::string::npos);
            h.visit([wantMax](auto& ds) { ds.setMinHeap(!wantMax); });
            for (const auto& tok : preset.tokens) {
                h.insertToken(tok);
            }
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
    explicit HeapState(const sf::Font& f)
        : font(f), holder(f), camera({660.f, 360.f}, {1280.f, 760.f}) {}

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
            cb.onRemove = [this](const std::string& /*tok*/) {
                slide.recordAndRun(holder, font, [](auto& h) { h.visit([](auto& ds) { ds.extractRoot(); }); });
            };
            cb.onPreset = [this]() {
                auto list = Presets::heapPresets();
                if (!list.empty()) loadDidacticPreset(list[selectedPreset % list.size()]);
            };
            cb.onClear = [this]() {
                holder.clear();
                slide.resetBaseFromCurrent(holder);
            };
            cb.removeLabel = "Extraer Raiz";

            bool isMin = holder.visit([](const auto& ds) { return ds.getIsMinHeap(); });
            UIUtils::renderSlideOverlayBar(isMin ? "Binary Heap (Min-Heap)" : "Binary Heap (Max-Heap)",
                                           slide.getCurrentStep(), slide.getTotalSteps(),
                                           slide.isAutoPlaying(), holder.getStatus(),
                                           valueInput, sizeof(valueInput), cb);

            slide.updateAutoPlay(dt, animSpeed, holder);
            holder.step(dt * animSpeed);
            return StateID::None;
        }

        UIUtils::beginSidebar("Controles Binary Heap");
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            holder.clear();
            next_state = StateID::MainMenu;
        }
        UIUtils::renderSlideModeButton([this]() {
            slide.enter(holder);
            camera.setDefaultCenter({780.f, 360.f}, true);
        });
        ImGui::Separator();

        bool isMin = holder.visit([](const auto& ds) { return ds.getIsMinHeap(); });
        ImGui::TextColored(ImVec4(0.30f, 0.90f, 0.78f, 1.0f), "Tipo de Heap");
        float halfW = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
        if (isMin) {
            if (UIUtils::successButton("Min-Heap (Activo)", ImVec2(halfW, 0.f))) {}
        } else {
            if (ImGui::Button("Min-Heap", ImVec2(halfW, 0.f))) toggleMinMax(true);
        }
        ImGui::SameLine();
        if (!isMin) {
            if (UIUtils::successButton("Max-Heap (Activo)", ImVec2(halfW, 0.f))) {}
        } else {
            if (ImGui::Button("Max-Heap", ImVec2(halfW, 0.f))) toggleMinMax(false);
        }

        ImGui::Separator();
        UIUtils::renderTypeSelector(holder.getType(), [this](DataType t) { holder.switchType(t); });
        UIUtils::renderComparatorEditor(compExprBuf, sizeof(compExprBuf), compStatus, compValid,
            [this](const std::string& expr) { holder.applyComparator(expr, compStatus, compValid); });

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.30f, 0.90f, 0.78f, 1.0f), "Operaciones Heap");
        size_t sz = holder.visit([](const auto& ds) { return ds.getSize(); });
        ImGui::Text("Elementos: %zu", sz);
        ImGui::InputText("Valor", valueInput, sizeof(valueInput));
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Insertar (Sift-Up)")) holder.insertToken(tok);
        if (ImGui::Button("Extraer Raiz (Sift-Down)", ImVec2(-1, 0))) {
            holder.visit([](auto& ds) { ds.extractRoot(); });
        }
        if (ImGui::Button("Peek Raiz", ImVec2(-1, 0))) {
            holder.visit([](auto& ds) { ds.peek(); });
        }
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) holder.searchToken(tok);
        if (ImGui::Button("Borrar por Valor", ImVec2(-1, 0))) holder.removeToken(tok);
        if (UIUtils::dangerButton("Limpiar Heap")) holder.clear();

        UIUtils::renderColorPicker(holder.getNodeColor(), [this](sf::Color c) {
            holder.setNodeColor(c);
            slide.updateBaseColor(c);
        });

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Disposicion del Arbol");
        holder.visit([](auto& ds) {
            ImGui::SliderFloat("Espaciado X", &ds.getHSpacing(), 45.f, 170.f, "%.0f px");
            ImGui::SliderFloat("Espaciado Y", &ds.getVSpacing(), 60.f, 165.f, "%.0f px");
        });

        UIUtils::renderPresetsSection(Presets::heapPresets(), selectedPreset,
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
