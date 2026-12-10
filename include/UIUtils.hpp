/**
 * @file UIUtils.hpp
 * @brief Shared ImGui theme and reusable sidebar widgets for all visualizers.
 *
 * Provides the dark visual theme, docked left sidebar layout, semantic colored
 * buttons, data-type selector, custom comparator editor, playback controls,
 * file-loader panel, and animation color legend.
 */
#pragma once
#include <imgui.h>
#include <SFML/Graphics/Color.hpp>
#include <string>
#include <functional>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <vector>
#include "File_reader.hpp"
#include "ValueUtils.hpp"
#include "ExprComparator.hpp"
#include "Presets.hpp"

namespace UIUtils {

/**
 * @brief Configures ImGui with a rounded dark-slate theme and custom palette.
 */
inline void applyModernTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 4.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.WindowPadding = ImVec2(12.f, 12.f);
    style.FramePadding = ImVec2(8.f, 5.f);
    style.ItemSpacing = ImVec2(8.f, 7.f);
    style.WindowBorderSize = 1.0f;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg]         = ImVec4(0.11f, 0.12f, 0.16f, 0.96f);
    colors[ImGuiCol_ChildBg]          = ImVec4(0.13f, 0.15f, 0.20f, 0.90f);
    colors[ImGuiCol_PopupBg]          = ImVec4(0.12f, 0.14f, 0.19f, 0.98f);
    colors[ImGuiCol_Border]           = ImVec4(0.24f, 0.28f, 0.38f, 0.65f);
    colors[ImGuiCol_FrameBg]          = ImVec4(0.17f, 0.19f, 0.26f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]   = ImVec4(0.22f, 0.26f, 0.35f, 1.00f);
    colors[ImGuiCol_FrameBgActive]    = ImVec4(0.26f, 0.31f, 0.42f, 1.00f);
    colors[ImGuiCol_TitleBg]          = ImVec4(0.09f, 0.10f, 0.14f, 1.00f);
    colors[ImGuiCol_TitleBgActive]    = ImVec4(0.14f, 0.18f, 0.28f, 1.00f);
    colors[ImGuiCol_MenuBarBg]        = ImVec4(0.10f, 0.11f, 0.15f, 1.00f);
    colors[ImGuiCol_Button]           = ImVec4(0.21f, 0.36f, 0.58f, 0.85f);
    colors[ImGuiCol_ButtonHovered]    = ImVec4(0.27f, 0.46f, 0.72f, 1.00f);
    colors[ImGuiCol_ButtonActive]     = ImVec4(0.18f, 0.32f, 0.52f, 1.00f);
    colors[ImGuiCol_Header]           = ImVec4(0.22f, 0.38f, 0.60f, 0.80f);
    colors[ImGuiCol_HeaderHovered]    = ImVec4(0.28f, 0.48f, 0.75f, 0.95f);
    colors[ImGuiCol_SliderGrab]       = ImVec4(0.32f, 0.58f, 0.88f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.42f, 0.68f, 0.96f, 1.00f);
    colors[ImGuiCol_Separator]        = ImVec4(0.26f, 0.30f, 0.40f, 0.70f);
    colors[ImGuiCol_Text]             = ImVec4(0.93f, 0.95f, 0.98f, 1.00f);
    colors[ImGuiCol_TextDisabled]     = ImVec4(0.55f, 0.60f, 0.70f, 1.00f);
}

/**
 * @brief Opens a fixed, full-height sidebar window docked to the left edge.
 * @param title Window title shown in the sidebar header.
 * @param width Fixed width in pixels.
 * @return Result of ImGui::Begin(); caller must still call ImGui::End().
 */
inline bool beginSidebar(const char* title, float width = 285.f) {
    ImGui::SetNextWindowPos(ImVec2(0.f, 0.f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, ImGui::GetIO().DisplaySize.y), ImGuiCond_Always);
    return ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
}

/** @brief Renders a red-styled button for destructive actions (delete/clear). */
inline bool dangerButton(const char* label, ImVec2 size = ImVec2(-1.f, 0.f)) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.20f, 0.22f, 0.88f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.26f, 0.28f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.55f, 0.16f, 0.18f, 1.0f));
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

/** @brief Renders a green-styled button for primary constructive actions (insert/add). */
inline bool successButton(const char* label, ImVec2 size = ImVec2(-1.f, 0.f)) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.52f, 0.34f, 0.88f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.65f, 0.42f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.44f, 0.28f, 1.0f));
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

/** @brief Renders an amber-styled button for secondary highlighted actions (apply/load). */
inline bool accentButton(const char* label, ImVec2 size = ImVec2(-1.f, 0.f)) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.56f, 0.36f, 0.12f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.72f, 0.48f, 0.18f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.46f, 0.28f, 0.10f, 1.0f));
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

/**
 * @brief Renders a combo box to switch the active data type (int, double, string).
 * @param currentType  Currently active DataType.
 * @param onChangeType Callback invoked only when the user selects a different type.
 */
inline void renderTypeSelector(DataType currentType, std::function<void(DataType)> onChangeType) {
    ImGui::TextColored(ImVec4(0.60f, 0.88f, 1.0f, 1.0f), "Tipo de Dato Activo: <%s>", dataTypeName(currentType));
    int typeIdx = static_cast<int>(currentType);
    const char* types[] = {"int (Enteros)", "double (Decimales)", "string (Texto)"};
    ImGui::SetNextItemWidth(-1.f);
    if (ImGui::Combo("##DataTypeCombo", &typeIdx, types, 3)) {
        DataType chosen = static_cast<DataType>(typeIdx);
        if (chosen != currentType && onChangeType) {
            onChangeType(chosen);
        }
    }
    ImGui::TextDisabled("Auto-promocion: int -> double -> string");
}

/**
 * @brief Renders a collapsible editor for custom ExprComparator expressions.
 *
 * Includes quick-preset buttons (ascending, descending, by absolute value, and
 * by length with lexicographical tie-breaker) and displays validation feedback.
 * @param exprBuf     Editable null-terminated buffer holding the expression text.
 * @param bufSize     Capacity of @p exprBuf in bytes.
 * @param compStatus  Status/error string from the last compilation attempt.
 * @param compValid   True if the last compiled expression was valid.
 * @param onApplyExpr Callback invoked with the expression string to compile and apply.
 */
inline void renderComparatorEditor(char* exprBuf, size_t bufSize, std::string& compStatus, bool& compValid,
                                   std::function<void(const std::string&)> onApplyExpr) {
    if (ImGui::CollapsingHeader("Comparador (Arbol de Expresiones)")) {
        ImGui::TextDisabled("Variables: a, b | Func: len(), abs()");
        ImGui::SetNextItemWidth(-1.f);
        ImGui::InputText("##CompExpr", exprBuf, bufSize);

        float w = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
        if (ImGui::Button("a < b", ImVec2(w, 0.f))) {
            std::snprintf(exprBuf, bufSize, "%s", "a < b");
            onApplyExpr("a < b");
        }
        ImGui::SameLine();
        if (ImGui::Button("a > b", ImVec2(w, 0.f))) {
            std::snprintf(exprBuf, bufSize, "%s", "a > b");
            onApplyExpr("a > b");
        }
        if (ImGui::Button("abs(a) < abs(b)", ImVec2(w, 0.f))) {
            std::snprintf(exprBuf, bufSize, "%s", "abs(a) < abs(b)");
            onApplyExpr("abs(a) < abs(b)");
        }
        ImGui::SameLine();
        if (ImGui::Button("len(a) < len(b)", ImVec2(w, 0.f))) {
            std::snprintf(exprBuf, bufSize, "%s", "len(a) < len(b) || (len(a) == len(b) && a < b)");
            onApplyExpr(exprBuf);
        }

        if (accentButton("Validar y Aplicar Comparador")) {
            onApplyExpr(exprBuf);
        }

        if (!compStatus.empty()) {
            ImVec4 col = compValid ? ImVec4(0.35f, 0.90f, 0.55f, 1.0f) : ImVec4(0.95f, 0.35f, 0.35f, 1.0f);
            ImGui::TextColored(col, "%s", compStatus.c_str());
        }
    }
}

/**
 * @brief Renders animation speed, pause/resume, camera reset, queue depth, and status text.
 * @param speed          Animation speed multiplier (clamped to [0.25, 3.0]).
 * @param paused         Toggled by the Pause/Resume button.
 * @param statusMsg      Human-readable description of the current animation step.
 * @param pendingOps     Number of queued operations waiting to run.
 * @param onCenterCamera Callback to reset the scene camera.
 */
inline void renderPlaybackSection(float& speed, bool& paused, const std::string& statusMsg, size_t pendingOps, std::function<void()> onCenterCamera) {
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Animacion y Camara");
    ImGui::SliderFloat("Velocidad", &speed, 0.25f, 3.0f, "%.2fx");

    float halfW = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
    if (ImGui::Button(paused ? "Reanudar" : "Pausar", ImVec2(halfW, 0.f))) {
        paused = !paused;
    }
    ImGui::SameLine();
    if (ImGui::Button("Centrar", ImVec2(halfW, 0.f))) {
        if (onCenterCamera) onCenterCamera();
    }

    ImGui::Spacing();
    if (pendingOps > 0) {
        ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.35f, 1.0f), "Cola pendiente: %zu", pendingOps);
    }
    if (!statusMsg.empty()) {
        ImGui::TextWrapped("Estado: %s", statusMsg.c_str());
    }
}

/**
 * @brief Renders controls to insert 5 random items or load a sequence via native file dialog.
 * @param fileStatus      Output status message updated after file selection/loading.
 * @param onInsertRandom5 Callback invoked when the random-insert button is pressed.
 * @param onLoadRaw       Callback receiving parsed tokens on a successful file load.
 */
inline void renderFileLoaderSection(std::string& fileStatus,
                                    std::function<void()> onInsertRandom5,
                                    std::function<void(const RawSequenceResult&)> onLoadRaw) {
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Carga de Archivo / Aleatorio");

    if (ImGui::Button("Insertar 5 Aleatorios", ImVec2(-1.f, 0.f))) {
        if (onInsertRandom5) onInsertRandom5();
    }

    if (accentButton("Abrir Explorador de Archivos...")) {
        std::string selectedPath = FileReader::openNativeFileDialog();
        if (selectedPath.empty()) {
            fileStatus = "Seleccion cancelada.";
        } else {
            auto res = FileReader::loadRawTokens(selectedPath);
            fileStatus = res.message;
            if (res.success && onLoadRaw) {
                onLoadRaw(res);
            }
        }
    }
    ImGui::TextDisabled("Formatos: TXT, CSV, TSV, DOCX, PDF");

    if (!fileStatus.empty()) {
        ImGui::TextWrapped("%s", fileStatus.c_str());
    }
}

/**
 * @brief Renders the animation color legend and camera navigation hint.
 * @param includeRotation When true, adds the yellow entry for tree rotations / replacements.
 */
inline void renderLegend(bool includeRotation = false) {
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Leyenda");
    auto item = [](ImVec4 col, const char* txt) {
        ImGui::ColorButton(txt, col, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoPicker, ImVec2(12.f, 12.f));
        ImGui::SameLine();
        ImGui::TextUnformatted(txt);
    };
    item(ImVec4(0.90f, 0.25f, 0.25f, 1.f), "Recorrido / Insercion");
    item(ImVec4(0.15f, 0.80f, 0.90f, 1.f), "Busqueda");
    item(ImVec4(0.20f, 0.82f, 0.40f, 1.f), "Encontrado");
    item(ImVec4(1.00f, 0.62f, 0.15f, 1.f), "Borrado");
    if (includeRotation) {
        item(ImVec4(0.95f, 0.82f, 0.20f, 1.f), "Rotacion / Reemplazo");
    }
    ImGui::Spacing();
    ImGui::TextDisabled("Click Der: Mover | Rueda: Zoom");
}

/**
 * @brief Renders an RGB node color picker alongside 5 one-click theme swatches.
 */
inline void renderColorPicker(sf::Color currentColor,
                              std::function<void(sf::Color)> onApply,
                              const char* label = "Color de Nodos") {
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "%s", label);

    float col[3] = {
        currentColor.r / 255.f,
        currentColor.g / 255.f,
        currentColor.b / 255.f
    };

    if (ImGui::ColorEdit3("##NodeColorEdit", col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel)) {
        sf::Color chosen(
            static_cast<std::uint8_t>(std::clamp(col[0] * 255.f, 0.f, 255.f)),
            static_cast<std::uint8_t>(std::clamp(col[1] * 255.f, 0.f, 255.f)),
            static_cast<std::uint8_t>(std::clamp(col[2] * 255.f, 0.f, 255.f))
        );
        if (onApply) onApply(chosen);
    }

    static const sf::Color swatches[] = {
        sf::Color(46, 134, 222),   // Blue
        sf::Color(142, 68, 173),   // Purple
        sf::Color(211, 84, 0),     // Orange
        sf::Color(39, 174, 96),    // Green
        sf::Color(192, 57, 43)     // Crimson
    };
    static const char* swatchIds[] = {"##SwBlue", "##SwPurple", "##SwOrange", "##SwGreen", "##SwRed"};
    for (int i = 0; i < 5; ++i) {
        ImGui::SameLine();
        ImVec4 c4(swatches[i].r / 255.f, swatches[i].g / 255.f, swatches[i].b / 255.f, 1.f);
        if (ImGui::ColorButton(swatchIds[i], c4, ImGuiColorEditFlags_NoTooltip, ImVec2(20.f, 20.f))) {
            if (onApply) onApply(swatches[i]);
        }
    }
}

/**
 * @brief Renders a didactic/worst-case preset selector with a one-click animated loader.
 */
inline void renderPresetsSection(const std::vector<DidacticPreset>& presets,
                                 int& selectedIdx,
                                 std::function<void(const DidacticPreset&)> onLoad) {
    if (presets.empty()) return;
    if (selectedIdx < 0 || selectedIdx >= static_cast<int>(presets.size())) selectedIdx = 0;

    ImGui::Separator();
    ImGui::TextColored(ImVec4(1.0f, 0.84f, 0.42f, 1.0f), "Presets Didacticos / Peor Caso");

    std::vector<const char*> names;
    names.reserve(presets.size());
    for (const auto& p : presets) names.push_back(p.name.c_str());

    ImGui::SetNextItemWidth(-1.f);
    ImGui::Combo("##PresetCombo", &selectedIdx, names.data(), static_cast<int>(names.size()));
    ImGui::TextWrapped("%s", presets[selectedIdx].hint.c_str());

    if (accentButton("Cargar Preset (Animado)")) {
        if (onLoad) onLoad(presets[selectedIdx]);
    }
}

/**
 * @brief Renders the prominent Presentation / Slide Mode toggle button in sidebars.
 */
inline void renderSlideModeButton(std::function<void()> onEnterSlide) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.36f, 0.25f, 0.64f, 0.92f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.48f, 0.34f, 0.82f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.28f, 0.18f, 0.52f, 1.0f));
    if (ImGui::Button("Modo Presentacion (Slide)", ImVec2(-1.f, 0.f))) {
        if (onEnterSlide) onEnterSlide();
    }
    ImGui::PopStyleColor(3);
}

/**
 * @brief Callbacks bundling quick live-demo actions inside Slide Mode.
 */
struct SlideOverlayCallbacks {
    std::function<void()> onFirst;
    std::function<void()> onPrev;
    std::function<void()> onNext;
    std::function<void()> onLast;
    std::function<void(int)> onJump;
    std::function<void()> onTogglePlay;
    std::function<void()> onCenter;
    std::function<void()> onExitSlide;

    // Optional compact input/action callbacks (pass empty functions when not applicable, e.g. Sorting).
    std::function<void(const std::string&)> onInsert;
    std::function<void(const std::string&)> onSearch;
    std::function<void(const std::string&)> onRemove;
    std::function<void()> onPreset;
    std::function<void()> onClear;
    const char* insertLabel = "Insertar";
    const char* removeLabel = "Borrar";
    const char* presetLabel = "Peor Caso";
};

/**
 * @brief Renders the top step-caption banner and bottom floating Prev/Next bar for Slide Mode.
 */
inline void renderSlideOverlayBar(const char* title,
                                  int currentStep,
                                  int totalSteps,
                                  bool isAutoPlaying,
                                  const std::string& statusMsg,
                                  char* quickValueBuf,
                                  size_t quickValueBufSize,
                                  const SlideOverlayCallbacks& cb) {
    ImVec2 disp = ImGui::GetIO().DisplaySize;

    // Top-center floating slide caption banner for classroom visibility.
    float topW = std::min(880.f, disp.x - 40.f);
    ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, 14.f), ImGuiCond_Always, ImVec2(0.5f, 0.f));
    ImGui::SetNextWindowSize(ImVec2(topW, 0.f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.88f);
    if (ImGui::Begin("##SlideTopBanner", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetWindowFontScale(1.18f);
        ImGui::TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1.0f), "%s", title);
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.98f, 0.84f, 0.38f, 1.0f), "  |  Paso %d / %d", currentStep, totalSteps);
        ImGui::SetWindowFontScale(1.0f);
        if (!statusMsg.empty()) {
            ImGui::TextWrapped("%s", statusMsg.c_str());
        }
    }
    ImGui::End();

    // Bottom-center floating Slide control bar with Prev/Next and compact quick-demo triggers.
    float botW = std::min(960.f, disp.x - 36.f);
    ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y - 16.f), ImGuiCond_Always, ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(botW, 0.f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.92f);
    if (ImGui::Begin("##SlideBottomControls", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize)) {

        if (quickValueBuf && (cb.onInsert || cb.onSearch || cb.onRemove || cb.onPreset || cb.onClear)) {
            ImGui::SetNextItemWidth(135.f);
            ImGui::InputTextWithHint("##SlideValInput", "Valor...", quickValueBuf, quickValueBufSize);
            std::string tok(quickValueBuf);
            size_t a = tok.find_first_not_of(" \t\r\n");
            tok = (a == std::string::npos) ? "" : tok.substr(a, tok.find_last_not_of(" \t\r\n") - a + 1);

            if (cb.onInsert) {
                ImGui::SameLine();
                if (successButton(cb.insertLabel, ImVec2(92.f, 0.f))) cb.onInsert(tok);
            }
            if (cb.onSearch) {
                ImGui::SameLine();
                if (ImGui::Button("Buscar", ImVec2(82.f, 0.f))) cb.onSearch(tok);
            }
            if (cb.onRemove) {
                ImGui::SameLine();
                if (ImGui::Button(cb.removeLabel, ImVec2(88.f, 0.f))) cb.onRemove(tok);
            }
            if (cb.onPreset) {
                ImGui::SameLine();
                if (accentButton(cb.presetLabel, ImVec2(118.f, 0.f))) cb.onPreset();
            }
            if (cb.onClear) {
                ImGui::SameLine();
                if (dangerButton("Limpiar", ImVec2(82.f, 0.f))) cb.onClear();
            }
            ImGui::Separator();
        }

        if (ImGui::Button("|< Inicio", ImVec2(82.f, 30.f)) && cb.onFirst) cb.onFirst();
        ImGui::SameLine();
        if (ImGui::Button("< Prev", ImVec2(86.f, 30.f)) && cb.onPrev) cb.onPrev();
        ImGui::SameLine();

        int sliderVal = currentStep;
        int maxStep = std::max(1, totalSteps);
        ImGui::SetNextItemWidth(std::max(140.f, botW - 650.f));
        if (ImGui::SliderInt("##SlideStepSlider", &sliderVal, 0, maxStep, "%d") && cb.onJump && totalSteps > 0) {
            cb.onJump(sliderVal);
        }

        ImGui::SameLine();
        if (successButton("Next >", ImVec2(86.f, 30.f)) && cb.onNext) cb.onNext();
        ImGui::SameLine();
        if (ImGui::Button("Final >|", ImVec2(82.f, 30.f)) && cb.onLast) cb.onLast();
        ImGui::SameLine();
        if (ImGui::Button(isAutoPlaying ? "Pausa" : "Play", ImVec2(72.f, 30.f)) && cb.onTogglePlay) cb.onTogglePlay();
        ImGui::SameLine();
        if (ImGui::Button("Centrar", ImVec2(76.f, 30.f)) && cb.onCenter) cb.onCenter();
        ImGui::SameLine();
        if (dangerButton("Salir Slide", ImVec2(106.f, 30.f)) && cb.onExitSlide) cb.onExitSlide();

        ImGui::TextDisabled("Atajos: [Flecha Der / Espacio] Next  |  [Flecha Izq] Prev  |  [Esc] Salir  |  Click Der: Mover  |  Rueda: Zoom");
    }
    ImGui::End();
}

} // namespace UIUtils
