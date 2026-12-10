/**
 * @file HashTableState.hpp
 * @brief Interactive visualizer screen for the 5-mode Hash Table with Slide Mode and presets.
 */
#pragma once
#include "State.hpp"
#include "HashTable.hpp"
#include "TypedStructureHolder.hpp"
#include "SlideController.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include "Presets.hpp"
#include <imgui.h>
#include <string>
#include <cmath>
#include <cstdio>

/**
 * @brief UI state managing HashTable strategies, prime resizing, load factor, and Slide Mode.
 */
class HashTableState : public State {
private:
    const sf::Font& font;
    TypedStructureHolder<HashTable> holder;
    SlideController<HashTable> slide;
    char valueInput[64] = "";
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
        auto runPreset = [preset](TypedStructureHolder<HashTable>& h) {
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
    explicit HashTableState(const sf::Font& f)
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

        size_t cap = holder.visit([](const auto& ds) { return ds.getCapacity(); });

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
            cb.onPreset = [this, cap]() {
                auto list = Presets::hashPresets(cap);
                if (!list.empty()) loadDidacticPreset(list[selectedPreset % list.size()]);
            };
            cb.onClear = [this]() {
                holder.clear();
                slide.resetBaseFromCurrent(holder);
            };

            HashMode curMode = holder.visit([](const auto& ds) { return ds.getMode(); });
            std::string title = std::string("Tabla Hash - ") + HashTable<int>::modeDisplayName(curMode);
            UIUtils::renderSlideOverlayBar(title.c_str(), slide.getCurrentStep(), slide.getTotalSteps(),
                                           slide.isAutoPlaying(), holder.getStatus(),
                                           valueInput, sizeof(valueInput), cb);

            slide.updateAutoPlay(dt, animSpeed, holder);
            holder.step(dt * animSpeed);
            return StateID::None;
        }

        UIUtils::beginSidebar("Controles Tabla Hash", 295.f);
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            holder.clear();
            next_state = StateID::MainMenu;
        }
        UIUtils::renderSlideModeButton([this]() {
            slide.enter(holder);
            camera.setDefaultCenter({780.f, 360.f}, true);
        });
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.45f, 0.80f, 1.0f, 1.0f), "Estrategia de Colision");
        int modeIdx = holder.visit([](const auto& ds) { return static_cast<int>(ds.getMode()); });
        const char* modeNames[] = {
            "Cubetas: Listas Enlazadas",
            "Cubetas: Arboles BST",
            "Sondeo Lineal",
            "Sondeo Cuadratico",
            "Doble Hashing"
        };
        ImGui::SetNextItemWidth(-1.f);
        if (ImGui::Combo("##HashMode", &modeIdx, modeNames, 5)) {
            HashMode chosen = static_cast<HashMode>(modeIdx);
            holder.visit([chosen](auto& ds) { ds.setMode(chosen); });
        }

        // Prime capacity selector + dynamic doubling/shrinking rehash controls
        const size_t primes[] = {7, 11, 13, 17, 23, 29, 37, 47, 53};
        const char* primeLabels[] = {
            "m = 7 (Primo)", "m = 11 (Primo)", "m = 13 (Primo)",
            "m = 17 (Primo)", "m = 23 (Primo)", "m = 29 (Primo)",
            "m = 37 (Primo)", "m = 47 (Primo)", "m = 53 (Primo)"
        };
        int capIdx = 1;
        for (int i = 0; i < 9; ++i) {
            if (cap == primes[i]) capIdx = i;
        }
        ImGui::SetNextItemWidth(-1.f);
        if (ImGui::Combo("##HashCap", &capIdx, primeLabels, 9)) {
            size_t newCap = primes[capIdx];
            holder.visit([newCap](auto& ds) { ds.rehashTo(newCap); });
        }

        float halfRehashW = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
        if (ImGui::Button("Duplicar (~2x)", ImVec2(halfRehashW, 0.f))) {
            holder.visit([](auto& ds) { ds.rehashGrowDouble(); });
        }
        ImGui::SameLine();
        if (ImGui::Button("Reducir (~m/2)", ImVec2(halfRehashW, 0.f))) {
            holder.visit([](auto& ds) { ds.rehashShrinkHalf(); });
        }

        bool autoDyn = holder.visit([](auto& ds) {
            ImGui::Checkbox("Redimension Dinamica (Auto)", &ds.getAutoRehashRef());
            return ds.getAutoRehashRef();
        });
        if (autoDyn) {
            holder.visit([](auto& ds) {
                float& growT = ds.getGrowThresholdRef();
                float& shrinkT = ds.getShrinkThresholdRef();
                int growPct = static_cast<int>(std::lround(growT * 100.f));
                int shrinkPct = static_cast<int>(std::lround(shrinkT * 100.f));
                if (ImGui::SliderInt("Crecer >=", &growPct, 50, 90, "%d%%")) {
                    growT = static_cast<float>(growPct) / 100.f;
                    shrinkT = std::min(shrinkT, growT * 0.45f);
                }
                int maxShrinkPct = std::max(5, static_cast<int>(growT * 45.f));
                if (ImGui::SliderInt("Reducir <=", &shrinkPct, 5, maxShrinkPct, "%d%%")) {
                    shrinkT = static_cast<float>(shrinkPct) / 100.f;
                }
            });
        }

        size_t sz = holder.visit([](const auto& ds) { return ds.getSize(); });
        size_t cols = holder.visit([](const auto& ds) { return ds.getCollisions(); });
        float alpha = holder.visit([](const auto& ds) { return ds.getLoadFactor(); });
        float growLimit = holder.visit([](auto& ds) { return ds.getGrowThresholdRef(); });
        bool isOA = holder.visit([](const auto& ds) { return ds.isOpenAddressingMode(); });
        size_t tombs = holder.visit([](const auto& ds) { return ds.getTombstoneCount(); });

        ImVec4 alphaCol = (alpha >= growLimit) ? ImVec4(0.95f, 0.35f, 0.35f, 1.f)
                         : (alpha >= growLimit * 0.72f ? ImVec4(0.95f, 0.78f, 0.25f, 1.f) : ImVec4(0.35f, 0.90f, 0.55f, 1.f));
        ImGui::Text("Elementos: %zu / %zu  |  Colisiones: %zu", sz, cap, cols);
        if (isOA) {
            ImGui::Text("Tumbas DEL: %zu  |  Carga efect.: %.0f%%", tombs,
                        holder.visit([](const auto& ds) { return ds.getEffectiveLoadFactor() * 100.f; }));
        }
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, alphaCol);
        char alphaOverlay[48];
        std::snprintf(alphaOverlay, sizeof(alphaOverlay), "Carga alpha: %.0f%%", alpha * 100.f);
        ImGui::ProgressBar(std::min(1.0f, alpha), ImVec2(-1.f, 0.f), alphaOverlay);
        ImGui::PopStyleColor();

        ImGui::Separator();
        UIUtils::renderTypeSelector(holder.getType(), [this](DataType t) { holder.switchType(t); });

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.45f, 0.80f, 1.0f, 1.0f), "Operaciones Hash");
        ImGui::InputText("Clave", valueInput, sizeof(valueInput));
        std::string tok = trimmed(valueInput);

        if (UIUtils::successButton("Insertar")) holder.insertToken(tok);
        if (ImGui::Button("Buscar", ImVec2(-1, 0))) holder.searchToken(tok);
        if (ImGui::Button("Borrar", ImVec2(-1, 0))) holder.removeToken(tok);
        if (UIUtils::dangerButton("Limpiar Tabla")) holder.clear();

        UIUtils::renderColorPicker(holder.getNodeColor(), [this](sf::Color c) {
            holder.setNodeColor(c);
            slide.updateBaseColor(c);
        });

        UIUtils::renderPresetsSection(Presets::hashPresets(cap), selectedPreset,
            [this](const DidacticPreset& p) { loadDidacticPreset(p); });

        UIUtils::renderPlaybackSection(animSpeed, paused, holder.getStatus(), holder.getPendingOperationsCount(), [this]() {
            camera.reset();
        });

        UIUtils::renderFileLoaderSection(fileStatus,
            [this]() { holder.insertRandom(5); fileStatus = "5 claves aleatorias encoladas"; },
            [this](const RawSequenceResult& res) { holder.loadRawSequence(res); });

        UIUtils::renderLegend(false);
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
