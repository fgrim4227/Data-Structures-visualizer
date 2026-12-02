/**
 * @file SortingState.hpp
 * @brief Interactive sorting visualizer supporting 6 algorithms via step recording and playback.
 */
#pragma once
#include "State.hpp"
#include "CameraController.hpp"
#include "DrawUtils.hpp"
#include "UIUtils.hpp"
#include "ExprComparator.hpp"
#include "File_reader.hpp"
#include "ValueUtils.hpp"
#include <imgui.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>

/** @brief Supported sorting algorithms selectable from the UI combo box. */
enum class SortAlgo {
    Bubble = 0,
    Selection = 1,
    Insertion = 2,
    Merge = 3,
    Quick = 4,
    Heap = 5
};

/**
 * @brief Atomic visual event recorded while executing a sorting algorithm on a working copy.
 *
 * Recording steps up front decouples algorithm recursion from frame-by-frame animation,
 * enabling pause, single-step (+1), variable playback speed, and exact comparison/swap metrics.
 */
struct SortStep {
    enum class Kind { Compare, Swap, Overwrite, SetPivot, MarkSorted };
    Kind kind;
    int i = -1;
    int j = -1;
    ExprComp::Value newVal;
};

/**
 * @brief UI state visualizing Bubble, Selection, Insertion, Merge, Quick, and Heap Sort.
 *
 * Runs the selected algorithm once on a working copy of the dataset to populate a
 * flat list of SortStep events, then replays those events against the visible bar array
 * at a configurable steps-per-second rate. Ordering is controlled by a user-editable
 * ExprComparator AST.
 */
class SortingState : public State {
private:
    const sf::Font& font;
    CameraController camera;

    DataType dataType = DataType::Int;
    std::vector<ExprComp::Value> data;
    std::vector<ExprComp::Value> initialBackup;
    std::vector<bool> sortedMask;

    std::vector<SortStep> steps;
    size_t stepIndex = 0;
    bool running = false;
    bool paused = false;
    bool finished = false;
    float stepAccum = 0.f;
    float stepsPerSec = 18.f;

    int highlightA = -1;
    int highlightB = -1;
    bool isSwapFrame = false;
    int pivotIdx = -1;

    size_t comparisonsCount = 0;
    size_t swapsCount = 0;

    int selectedAlgo = 0;
    int arraySize = 20;
    char compExprBuf[128] = "a < b";
    std::string compStatus = "AST valido: (a < b)";
    bool compValid = true;
    std::shared_ptr<ExprComp::ExprNode> compAST;
    std::string fileStatus;
    std::string statusMsg = "Listo para ordenar";

    /** @brief Returns the display label (including Big-O complexity) for algorithm index @p idx. */
    const char* algoName(int idx) const {
        static const char* names[] = {
            "Bubble Sort  O(n^2)",
            "Selection Sort  O(n^2)",
            "Insertion Sort  O(n^2)",
            "Merge Sort  O(n log n)",
            "Quick Sort  O(n log n)",
            "Heap Sort  O(n log n)"
        };
        return (idx >= 0 && idx < 6) ? names[idx] : names[0];
    }

    /** @brief Evaluates whether @p a precedes @p b using the active comparator AST (or default `<`). */
    bool cmpValues(const ExprComp::Value& a, const ExprComp::Value& b) const {
        if (compAST) return compAST->eval(a, b).asBool();
        if (a.isString && b.isString) return a.str < b.str;
        return a.num < b.num;
    }

    /** @brief Clears recorded steps, playback flags, highlights, and live counters. */
    void resetVisualState() {
        steps.clear();
        stepIndex = 0;
        running = false;
        paused = false;
        finished = false;
        stepAccum = 0.f;
        highlightA = -1;
        highlightB = -1;
        pivotIdx = -1;
        isSwapFrame = false;
        comparisonsCount = 0;
        swapsCount = 0;
        sortedMask.assign(data.size(), false);
    }

    /**
     * @brief Generates a fresh dataset of @c arraySize elements and snapshots @c initialBackup.
     * @param mode 0 = random, 1 = reverse-sorted (int), 2 = nearly sorted (int with 2 random swaps).
     */
    void generateDataset(int mode) {
        data.clear();
        for (int i = 0; i < arraySize; ++i) {
            if (dataType == DataType::Int) {
                int v = 5 + std::rand() % 95;
                if (mode == 1) v = 5 + (arraySize - i) * (90 / std::max(1, arraySize));
                else if (mode == 2) v = 5 + i * (90 / std::max(1, arraySize));
                data.push_back(ExprComp::Value::fromNum(static_cast<double>(v)));
            } else if (dataType == DataType::Double) {
                double v = generateRandomValue<double>();
                data.push_back(ExprComp::Value::fromNum(v));
            } else {
                data.push_back(ExprComp::Value::fromStr(generateRandomValue<std::string>()));
            }
        }
        if (mode == 2 && data.size() >= 4) {
            for (int k = 0; k < 2; ++k) {
                int a = std::rand() % static_cast<int>(data.size());
                int b = std::rand() % static_cast<int>(data.size());
                std::swap(data[a], data[b]);
            }
        }
        initialBackup = data;
        resetVisualState();
        statusMsg = "Nuevo conjunto generado (" + std::to_string(data.size()) + " elementos).";
    }

    // ---- Step recorders (each sorts a working copy while emitting SortStep events) ----

    /** @brief Records Bubble Sort comparisons, adjacent swaps, and trailing sorted markers. */
    void recordBubble(std::vector<ExprComp::Value>& arr) {
        int n = static_cast<int>(arr.size());
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n - i - 1; ++j) {
                steps.push_back({SortStep::Kind::Compare, j, j + 1, {}});
                if (cmpValues(arr[j + 1], arr[j])) {
                    std::swap(arr[j], arr[j + 1]);
                    steps.push_back({SortStep::Kind::Swap, j, j + 1, {}});
                }
            }
            steps.push_back({SortStep::Kind::MarkSorted, n - i - 1, -1, {}});
        }
    }

    /** @brief Records Selection Sort minimum/best tracking (as SetPivot) and prefix swaps. */
    void recordSelection(std::vector<ExprComp::Value>& arr) {
        int n = static_cast<int>(arr.size());
        for (int i = 0; i < n; ++i) {
            int best = i;
            steps.push_back({SortStep::Kind::SetPivot, best, -1, {}});
            for (int j = i + 1; j < n; ++j) {
                steps.push_back({SortStep::Kind::Compare, best, j, {}});
                if (cmpValues(arr[j], arr[best])) {
                    best = j;
                    steps.push_back({SortStep::Kind::SetPivot, best, -1, {}});
                }
            }
            if (best != i) {
                std::swap(arr[i], arr[best]);
                steps.push_back({SortStep::Kind::Swap, i, best, {}});
            }
            steps.push_back({SortStep::Kind::MarkSorted, i, -1, {}});
        }
    }

    /** @brief Records Insertion Sort key shifts via Overwrite steps. */
    void recordInsertion(std::vector<ExprComp::Value>& arr) {
        int n = static_cast<int>(arr.size());
        if (n > 0) steps.push_back({SortStep::Kind::MarkSorted, 0, -1, {}});
        for (int i = 1; i < n; ++i) {
            ExprComp::Value key = arr[i];
            int j = i - 1;
            steps.push_back({SortStep::Kind::SetPivot, i, -1, {}});
            while (j >= 0) {
                steps.push_back({SortStep::Kind::Compare, j, j + 1, {}});
                if (cmpValues(key, arr[j])) {
                    arr[j + 1] = arr[j];
                    steps.push_back({SortStep::Kind::Overwrite, j + 1, j, arr[j]});
                    j--;
                } else {
                    break;
                }
            }
            arr[j + 1] = key;
            steps.push_back({SortStep::Kind::Overwrite, j + 1, -1, key});
        }
        for (int i = 0; i < n; ++i) steps.push_back({SortStep::Kind::MarkSorted, i, -1, {}});
    }

    /** @brief Recursively records top-down Merge Sort comparisons and merged Overwrite steps. */
    void recordMergeRec(std::vector<ExprComp::Value>& arr, int l, int r) {
        if (l >= r) return;
        int m = l + (r - l) / 2;
        recordMergeRec(arr, l, m);
        recordMergeRec(arr, m + 1, r);

        std::vector<ExprComp::Value> left(arr.begin() + l, arr.begin() + m + 1);
        std::vector<ExprComp::Value> right(arr.begin() + m + 1, arr.begin() + r + 1);

        size_t i = 0, j = 0;
        int k = l;
        while (i < left.size() && j < right.size()) {
            steps.push_back({SortStep::Kind::Compare, l + static_cast<int>(i), m + 1 + static_cast<int>(j), {}});
            if (!cmpValues(right[j], left[i])) {
                arr[k] = left[i++];
            } else {
                arr[k] = right[j++];
            }
            steps.push_back({SortStep::Kind::Overwrite, k, -1, arr[k]});
            k++;
        }
        while (i < left.size()) {
            arr[k] = left[i++];
            steps.push_back({SortStep::Kind::Overwrite, k, -1, arr[k]});
            k++;
        }
        while (j < right.size()) {
            arr[k] = right[j++];
            steps.push_back({SortStep::Kind::Overwrite, k, -1, arr[k]});
            k++;
        }
    }

    /** @brief Recursively records Lomuto-partition Quick Sort using the last element as pivot. */
    void recordQuickRec(std::vector<ExprComp::Value>& arr, int low, int high) {
        if (low > high) return;
        if (low == high) {
            steps.push_back({SortStep::Kind::MarkSorted, low, -1, {}});
            return;
        }
        ExprComp::Value pivot = arr[high];
        steps.push_back({SortStep::Kind::SetPivot, high, -1, {}});
        int i = low - 1;
        for (int j = low; j < high; ++j) {
            steps.push_back({SortStep::Kind::Compare, j, high, {}});
            if (cmpValues(arr[j], pivot)) {
                i++;
                if (i != j) {
                    std::swap(arr[i], arr[j]);
                    steps.push_back({SortStep::Kind::Swap, i, j, {}});
                }
            }
        }
        if (i + 1 != high) {
            std::swap(arr[i + 1], arr[high]);
            steps.push_back({SortStep::Kind::Swap, i + 1, high, {}});
        }
        int p = i + 1;
        steps.push_back({SortStep::Kind::MarkSorted, p, -1, {}});
        recordQuickRec(arr, low, p - 1);
        recordQuickRec(arr, p + 1, high);
    }

    /** @brief Sifts down index @p i within a heap of size @p n using 2i+1 / 2i+2 child indices. */
    void heapifyRec(std::vector<ExprComp::Value>& arr, int n, int i) {
        int extreme = i;
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        if (l < n) {
            steps.push_back({SortStep::Kind::Compare, extreme, l, {}});
            if (cmpValues(arr[extreme], arr[l])) extreme = l;
        }
        if (r < n) {
            steps.push_back({SortStep::Kind::Compare, extreme, r, {}});
            if (cmpValues(arr[extreme], arr[r])) extreme = r;
        }
        if (extreme != i) {
            std::swap(arr[i], arr[extreme]);
            steps.push_back({SortStep::Kind::Swap, i, extreme, {}});
            heapifyRec(arr, n, extreme);
        }
    }

    /** @brief Records bottom-up heap construction followed by repeated root extraction. */
    void recordHeap(std::vector<ExprComp::Value>& arr) {
        int n = static_cast<int>(arr.size());
        for (int i = n / 2 - 1; i >= 0; --i) heapifyRec(arr, n, i);
        for (int i = n - 1; i > 0; --i) {
            std::swap(arr[0], arr[i]);
            steps.push_back({SortStep::Kind::Swap, 0, i, {}});
            steps.push_back({SortStep::Kind::MarkSorted, i, -1, {}});
            heapifyRec(arr, i, 0);
        }
        if (n > 0) steps.push_back({SortStep::Kind::MarkSorted, 0, -1, {}});
    }

    /** @brief Restores @c initialBackup, records all SortSteps on a copy, and begins playback. */
    void startSort() {
        if (data.empty()) return;
        data = initialBackup;
        resetVisualState();
        std::vector<ExprComp::Value> work = data;

        switch (static_cast<SortAlgo>(selectedAlgo)) {
            case SortAlgo::Bubble:    recordBubble(work); break;
            case SortAlgo::Selection: recordSelection(work); break;
            case SortAlgo::Insertion: recordInsertion(work); break;
            case SortAlgo::Merge:
                recordMergeRec(work, 0, static_cast<int>(work.size()) - 1);
                for (int i = 0; i < static_cast<int>(work.size()); ++i)
                    steps.push_back({SortStep::Kind::MarkSorted, i, -1, {}});
                break;
            case SortAlgo::Quick:     recordQuickRec(work, 0, static_cast<int>(work.size()) - 1); break;
            case SortAlgo::Heap:      recordHeap(work); break;
        }

        running = true;
        paused = false;
        statusMsg = std::string("Ejecutando ") + algoName(selectedAlgo) + "...";
    }

    /** @brief Replays the next recorded SortStep onto @c data and updates highlight/metric state. */
    void applyOneStep() {
        if (stepIndex >= steps.size()) {
            running = false;
            finished = true;
            highlightA = highlightB = pivotIdx = -1;
            isSwapFrame = false;
            std::fill(sortedMask.begin(), sortedMask.end(), true);
            statusMsg = "Ordenamiento completado! (" + std::to_string(comparisonsCount) + " comp, " + std::to_string(swapsCount) + " movs)";
            return;
        }

        const auto& st = steps[stepIndex++];
        isSwapFrame = false;
        switch (st.kind) {
            case SortStep::Kind::Compare:
                highlightA = st.i;
                highlightB = st.j;
                comparisonsCount++;
                break;
            case SortStep::Kind::Swap:
                highlightA = st.i;
                highlightB = st.j;
                isSwapFrame = true;
                if (st.i >= 0 && st.j >= 0 && st.i < static_cast<int>(data.size()) && st.j < static_cast<int>(data.size())) {
                    std::swap(data[st.i], data[st.j]);
                }
                swapsCount++;
                break;
            case SortStep::Kind::Overwrite:
                highlightA = st.i;
                highlightB = st.j;
                isSwapFrame = true;
                if (st.i >= 0 && st.i < static_cast<int>(data.size())) {
                    data[st.i] = st.newVal;
                }
                swapsCount++;
                break;
            case SortStep::Kind::SetPivot:
                pivotIdx = st.i;
                break;
            case SortStep::Kind::MarkSorted:
                if (st.i >= 0 && st.i < static_cast<int>(sortedMask.size())) {
                    sortedMask[st.i] = true;
                }
                break;
        }
    }

    /** @brief Parses @p expr into an ExprComparator AST and updates validation feedback. */
    void compileComp(const std::string& expr) {
        ExprComp::Parser parser;
        auto res = parser.parse(expr);
        compStatus = res.message;
        compValid = res.valid;
        if (res.valid) {
            compAST = res.root;
        }
    }

public:
    /** @brief Constructs the sorting screen, compiles the default comparator, and seeds random data. */
    explicit SortingState(const sf::Font& f) : font(f), camera({640.f, 380.f}, {1280.f, 760.f}) {
        compileComp(compExprBuf);
        generateDataset(0);
    }

    /** @brief Forwards SFML input events to the pan/zoom camera controller. */
    StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) override {
        camera.handleEvent(window, event);
        return StateID::None;
    }

    /**
     * @brief Builds the ImGui sorting sidebar and advances step playback at @c stepsPerSec.
     * @param dt Elapsed frame time in seconds.
     * @return Target StateID if navigating away, or StateID::None to stay.
     */
    StateID update(float dt) override {
        StateID next_state = StateID::None;

        UIUtils::beginSidebar("Algoritmos de Ordenamiento", 295.f);
        if (ImGui::Button("<- Volver al Menu", ImVec2(-1, 0))) {
            resetVisualState();
            next_state = StateID::MainMenu;
        }
        ImGui::Separator();

        ImGui::TextColored(ImVec4(0.35f, 0.88f, 0.95f, 1.0f), "Algoritmo");
        const char* algos[] = {
            "Bubble Sort  O(n^2)",
            "Selection Sort  O(n^2)",
            "Insertion Sort  O(n^2)",
            "Merge Sort  O(n log n)",
            "Quick Sort  O(n log n)",
            "Heap Sort  O(n log n)"
        };
        ImGui::SetNextItemWidth(-1.f);
        ImGui::Combo("##AlgoCombo", &selectedAlgo, algos, 6);

        UIUtils::renderTypeSelector(dataType, [this](DataType t) {
            dataType = t;
            generateDataset(0);
        });

        UIUtils::renderComparatorEditor(compExprBuf, sizeof(compExprBuf), compStatus, compValid,
            [this](const std::string& expr) { compileComp(expr); });

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Datos de Entrada");
        if (ImGui::SliderInt("Tamano", &arraySize, 5, 45)) {
            generateDataset(0);
        }

        float w3 = (ImGui::GetContentRegionAvail().x - 16.f) / 3.f;
        if (ImGui::Button("Aleatorio", ImVec2(w3, 0.f))) generateDataset(0);
        ImGui::SameLine();
        if (ImGui::Button("Invertido", ImVec2(w3, 0.f))) generateDataset(1);
        ImGui::SameLine();
        if (ImGui::Button("Casi Ord.", ImVec2(w3, 0.f))) generateDataset(2);

        if (UIUtils::accentButton("Cargar desde Explorador...")) {
            std::string path = FileReader::openNativeFileDialog();
            if (path.empty()) {
                fileStatus = "Seleccion cancelada.";
            } else {
                auto res = FileReader::loadRawTokens(path);
                fileStatus = res.message;
                if (res.success) {
                    dataType = res.detectedType;
                    data.clear();
                    for (const auto& tok : res.tokens) {
                        // Cap loaded elements at 60 so bars remain legible on screen.
                        if (data.size() >= 60) break;
                        if (dataType == DataType::String) {
                            data.push_back(ExprComp::Value::fromStr(tok));
                        } else {
                            double v = 0.0;
                            if (parseValue<double>(tok, v)) data.push_back(ExprComp::Value::fromNum(v));
                        }
                    }
                    arraySize = static_cast<int>(data.size());
                    initialBackup = data;
                    resetVisualState();
                }
            }
        }
        if (!fileStatus.empty()) ImGui::TextWrapped("%s", fileStatus.c_str());

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.60f, 0.78f, 1.0f, 1.0f), "Reproduccion");
        if (UIUtils::successButton("Ordenar (Iniciar)")) startSort();

        float w2 = (ImGui::GetContentRegionAvail().x - 8.f) * 0.5f;
        if (ImGui::Button(paused ? "Reanudar" : "Pausar", ImVec2(w2, 0.f))) paused = !paused;
        ImGui::SameLine();
        if (ImGui::Button("Paso +1", ImVec2(w2, 0.f))) {
            if (!running && !finished) startSort();
            paused = true;
            applyOneStep();
        }
        if (UIUtils::dangerButton("Restaurar Original")) {
            data = initialBackup;
            resetVisualState();
            statusMsg = "Datos restaurados.";
        }

        ImGui::SliderFloat("Pasos/seg", &stepsPerSec, 1.f, 80.f, "%.0f/s");

        ImGui::Separator();
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.40f, 1.0f), "Metricas en Vivo");
        ImGui::Text("Comparaciones: %zu", comparisonsCount);
        ImGui::Text("Intercambios/Movs: %zu", swapsCount);
        ImGui::Text("Progreso: %zu / %zu pasos", stepIndex, steps.size());
        ImGui::TextWrapped("Estado: %s", statusMsg.c_str());

        ImGui::Separator();
        auto leg = [](ImVec4 c, const char* lbl) {
            ImGui::ColorButton(lbl, c, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoPicker, ImVec2(12.f, 12.f));
            ImGui::SameLine(); ImGui::TextUnformatted(lbl);
        };
        leg(ImVec4(0.10f, 0.74f, 0.61f, 1.f), "Comparando");
        leg(ImVec4(0.91f, 0.30f, 0.24f, 1.f), "Intercambio / Escritura");
        leg(ImVec4(0.95f, 0.77f, 0.06f, 1.f), "Pivote / Seleccion");
        leg(ImVec4(0.18f, 0.80f, 0.44f, 1.f), "Ordenado");

        ImGui::End();

        // Skip stepping when transitioning out of this state.
        if (next_state != StateID::None) return next_state;

        // Fixed-rate accumulator replays multiple steps per frame at high stepsPerSec values.
        if (running && !paused) {
            stepAccum += dt * stepsPerSec;
            while (stepAccum >= 1.f && running) {
                stepAccum -= 1.f;
                applyOneStep();
            }
        }
        return next_state;
    }

    /** @brief Draws the background grid, header, baseline axis, and color-coded value bars. */
    void render(sf::RenderWindow& window) override {
        window.setView(camera.getView());
        DrawUtils::drawBackgroundGrid(window, camera.getView());

        // Top canvas header showing the active algorithm and comparator expression
        sf::Text header(font, std::string(algoName(selectedAlgo)) + "   |   Comparador: " + compExprBuf, 19);
        header.setPosition({330.f, 26.f});
        header.setFillColor(sf::Color(200, 225, 250));
        window.draw(header);

        if (!data.empty()) {
            float areaLeft = 330.f;
            float areaWidth = 910.f;
            float baseLineY = 660.f;
            float maxBarH = 520.f;

            double maxVal = 1.0;
            double minVal = 0.0;
            for (const auto& v : data) {
                double mag = v.isString ? static_cast<double>(v.str.size()) : std::abs(v.num);
                if (mag > maxVal) maxVal = mag;
                if (!v.isString && v.num < minVal) minVal = v.num;
            }
            if (maxVal < 1.0) maxVal = 1.0;

            float slotW = areaWidth / static_cast<float>(data.size());
            float barW = std::max(6.f, slotW - 5.f);

            // Baseline axis
            sf::RectangleShape axis({areaWidth + 20.f, 3.f});
            axis.setPosition({areaLeft - 10.f, baseLineY});
            axis.setFillColor(sf::Color(110, 125, 155));
            window.draw(axis);

            for (size_t i = 0; i < data.size(); ++i) {
                int idx = static_cast<int>(i);
                double mag = data[i].isString ? static_cast<double>(data[i].str.size()) : std::abs(data[i].num);
                float h = std::max(22.f, static_cast<float>((mag / maxVal) * maxBarH));

                // Priority order for bar color: active compare/swap > pivot > sorted > default
                sf::Color col(52, 152, 219);
                if (i < sortedMask.size() && sortedMask[i]) col = sf::Color(46, 204, 113);
                if (idx == pivotIdx) col = sf::Color(241, 196, 15);
                if (idx == highlightA || idx == highlightB) {
                    col = isSwapFrame ? sf::Color(231, 76, 60) : sf::Color(26, 188, 156);
                }

                float x = areaLeft + i * slotW + (slotW - barW) * 0.5f;
                sf::RectangleShape bar({barW, h});
                bar.setPosition({x, baseLineY - h});
                bar.setFillColor(col);
                bar.setOutlineThickness(1.5f);
                bar.setOutlineColor(sf::Color(225, 235, 250, 180));
                window.draw(bar);

                if (data.size() <= 30) {
                    std::string txt = data[i].isString ? data[i].str : formatValue(data[i].num);
                    if (txt.size() > 7) txt = txt.substr(0, 6) + ".";
                    unsigned int fontSize = (data.size() <= 16) ? 14 : 11;
                    sf::Text lbl(font, txt, fontSize);
                    sf::FloatRect b = lbl.getLocalBounds();
                    lbl.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
                    lbl.setPosition({x + barW * 0.5f, baseLineY - h - 14.f});
                    lbl.setFillColor(sf::Color(235, 242, 255));
                    window.draw(lbl);
                }
            }
        }

        window.setView(window.getDefaultView());
    }
};