#pragma once
#include <imgui.h>
#include <string>
#include <functional>
#include <cstdlib>
#include "File_reader.hpp"

namespace UIUtils {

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

inline bool beginSidebar(const char* title, float width = 265.f) {
    ImGui::SetNextWindowPos(ImVec2(0.f, 0.f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, ImGui::GetIO().DisplaySize.y), ImGuiCond_Always);
    return ImGui::Begin(title, nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
}

inline bool dangerButton(const char* label, ImVec2 size = ImVec2(-1.f, 0.f)) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.20f, 0.22f, 0.88f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.26f, 0.28f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.55f, 0.16f, 0.18f, 1.0f));
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

inline bool successButton(const char* label, ImVec2 size = ImVec2(-1.f, 0.f)) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.52f, 0.34f, 0.88f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.65f, 0.42f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.44f, 0.28f, 1.0f));
    bool clicked = ImGui::Button(label, size);
    ImGui::PopStyleColor(3);
    return clicked;
}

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

template <typename T>
inline void renderSequenceLoader(char* filenameBuffer, size_t bufSize, std::string& fileStatus, std::function<void(T)> onInsertValue) {
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Carga Masiva / Aleatorio");

    if (ImGui::Button("Insertar 5 Aleatorios", ImVec2(-1.f, 0.f))) {
        for (int i = 0; i < 5; ++i) {
            onInsertValue(static_cast<T>(1 + std::rand() % 99));
        }
        fileStatus = "5 valores aleatorios encolados";
    }

    ImGui::InputText("Archivo", filenameBuffer, bufSize);
    if (ImGui::Button("Cargar desde TXT", ImVec2(-1.f, 0.f))) {
        auto res = FileReader<T>::loadSequence(filenameBuffer);
        fileStatus = res.message;
        if (res.success) {
            for (const auto& val : res.values) {
                onInsertValue(val);
            }
        }
    }
    if (!fileStatus.empty()) {
        ImGui::TextColored(ImVec4(0.75f, 0.85f, 0.95f, 1.0f), "%s", fileStatus.c_str());
    }
}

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

} // namespace UIUtils
