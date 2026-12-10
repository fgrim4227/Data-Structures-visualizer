/**
 * @file BinaryHeap.hpp
 * @brief Visualized Binary Heap supporting dynamic Min-Heap / Max-Heap switching and Floyd heapify.
 *
 * Renders both a synchronized complete-binary-tree top view (via Reingold-Tilford layout)
 * and a contiguous bottom array strip with [i] index labels. Sift-up and sift-down
 * swaps physically glide both circular tree nodes and rectangular array cells.
 */
#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include "TreeLayout.hpp"
#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <utility>

/**
 * @brief Animated array-backed Binary Heap (Min-Heap or Max-Heap).
 * @tparam T Comparable value type managed by DataStructure<T>.
 */
template <typename T>
class BinaryHeap : public DataStructure<T> {
private:
    /** @brief One array slot pairing heap value with its synchronized tree and array-cell visuals. */
    struct HeapSlot {
        T data{};
        std::unique_ptr<VisualNode> treeVisual;
        std::unique_ptr<VisualNode> cellVisual;
    };

    std::vector<HeapSlot> slots;
    const sf::Font& font;
    bool isMinHeap = true;
    float hSpacing = 74.f;
    float vSpacing = 88.f;

    /** @brief Returns true if @p a should sit higher in the heap than @p b. */
    bool hasHigherPriority(const T& a, const T& b) const {
        return isMinHeap ? this->isLess(a, b) : this->isGreater(a, b);
    }

    /** @brief Updates "[i]" index sub-labels on both visuals for slot @p idx. */
    void refresh_index_label(size_t idx) {
        if (idx >= slots.size()) return;
        std::string idxStr = "[" + std::to_string(idx) + "]";
        if (slots[idx].treeVisual) slots[idx].treeVisual->setSubString(idxStr);
        if (slots[idx].cellVisual) slots[idx].cellVisual->setSubString(idxStr);
    }

    void refresh_all_labels() {
        for (size_t i = 0; i < slots.size(); ++i) {
            refresh_index_label(i);
        }
    }

    /** @brief Swaps data and visual ownership between two heap indices so nodes glide cleanly. */
    void swap_slots(size_t a, size_t b) {
        if (a >= slots.size() || b >= slots.size() || a == b) return;
        std::swap(slots[a], slots[b]);
        refresh_index_label(a);
        refresh_index_label(b);
    }

    /** @brief Appends a new HeapSlot at the back of the array. */
    void push_slot(const T& value, bool startTreeInvisible) {
        size_t idx = slots.size();
        std::string vStr = formatValue(value);
        HeapSlot s;
        s.data = value;
        s.treeVisual = std::make_unique<VisualNode>(vStr, font, 34.f, this->nodeColor);
        s.treeVisual->setSubString("[" + std::to_string(idx) + "]");
        if (startTreeInvisible) s.treeVisual->setOpacity(0);

        s.cellVisual = std::make_unique<VisualNode>(vStr, font, sf::Vector2f(62.f, 46.f), this->nodeColor);
        s.cellVisual->setSubString("[" + std::to_string(idx) + "]");
        slots.push_back(std::move(s));
    }

    /** @brief Synchronous sift-up helper used by insertImmediate. */
    void sift_up_immediate(size_t idx) {
        while (idx > 0) {
            size_t parent = (idx - 1) / 2;
            if (hasHigherPriority(slots[idx].data, slots[parent].data)) {
                swap_slots(idx, parent);
                idx = parent;
            } else {
                break;
            }
        }
    }

    /** @brief Synchronous sift-down helper used when toggling Min/Max polarity or Floyd rebuilds. */
    void sift_down_immediate(size_t idx) {
        size_t n = slots.size();
        while (true) {
            size_t best = idx;
            size_t l = 2 * idx + 1;
            size_t r = 2 * idx + 2;
            if (l < n && hasHigherPriority(slots[l].data, slots[best].data)) best = l;
            if (r < n && hasHigherPriority(slots[r].data, slots[best].data)) best = r;
            if (best == idx) break;
            swap_slots(idx, best);
            idx = best;
        }
    }

    /** @brief Chains one animated sift-up comparison/swap step at a time from @p idx. */
    void schedule_sift_up(size_t idx) {
        if (idx == 0 || idx >= slots.size()) {
            this->enqueueStatus(std::string("Heap ") + (isMinHeap ? "(Min-Heap)" : "(Max-Heap)") + " balanceado.");
            return;
        }
        size_t parent = (idx - 1) / 2;
        this->enqueueStatus("Comparando hijo [" + std::to_string(idx) + "] con padre [" + std::to_string(parent) + "]...");
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(241, 196, 15), 0.28f));
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[parent].treeVisual.get(), slots[parent].cellVisual.get(), sf::Color(26, 188, 156), 0.28f));

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, idx, parent]() -> bool {
            if (idx >= slots.size() || parent >= slots.size()) return false;
            if (hasHigherPriority(slots[idx].data, slots[parent].data)) {
                std::string childStr = formatValue(slots[idx].data);
                swap_slots(idx, parent);
                this->setStatus("Sift-Up: sube " + childStr + " a [" + std::to_string(parent) + "].");
                schedule_sift_up(parent);
                return true;
            }
            this->setStatus("Propiedad Heap cumplida en [" + std::to_string(idx) + "].");
            return false;
        }, 0.45f));
    }

    /** @brief Chains one animated sift-down comparison/swap step at a time from @p idx. */
    void schedule_sift_down(size_t idx) {
        size_t n = slots.size();
        size_t l = 2 * idx + 1;
        size_t r = 2 * idx + 2;
        if (l >= n) {
            this->enqueueStatus(std::string("Sift-Down completado (") + (isMinHeap ? "Min-Heap" : "Max-Heap") + ").");
            return;
        }

        size_t cand = l;
        if (r < n && hasHigherPriority(slots[r].data, slots[l].data)) {
            cand = r;
        }

        this->enqueueStatus("Comparando [" + std::to_string(idx) + "] con hijo [" + std::to_string(cand) + "]...");
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(241, 196, 15), 0.28f));
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[cand].treeVisual.get(), slots[cand].cellVisual.get(), sf::Color(26, 188, 156), 0.28f));

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, idx]() -> bool {
            size_t curN = slots.size();
            size_t curL = 2 * idx + 1;
            size_t curR = 2 * idx + 2;
            size_t best = idx;
            if (curL < curN && hasHigherPriority(slots[curL].data, slots[best].data)) best = curL;
            if (curR < curN && hasHigherPriority(slots[curR].data, slots[best].data)) best = curR;
            if (best != idx) {
                std::string movedStr = formatValue(slots[best].data);
                swap_slots(idx, best);
                this->setStatus("Sift-Down: sube " + movedStr + " a [" + std::to_string(idx) + "].");
                schedule_sift_down(best);
                return true;
            }
            this->setStatus("Propiedad Heap restaurada en [" + std::to_string(idx) + "].");
            return false;
        }, 0.45f));
    }

    /** @brief Appends @p value at the end of the heap and animates sift-up restoration. */
    void perform_insert(T value) {
        std::string vStr = formatValue(value);
        size_t newIdx = slots.size();
        this->enqueueStatus("Insertando " + vStr + " en [" + std::to_string(newIdx) + "]...");
        push_slot(value, true);
        this->enqueueCommand(std::make_unique<FadeInCommand>(slots[newIdx].treeVisual.get(), 0.35f));
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[newIdx].treeVisual.get(), slots[newIdx].cellVisual.get(), sf::Color(46, 204, 113), 0.25f));
        schedule_sift_up(newIdx);
    }

    /** @brief Replaces root with the last leaf, pops the tail, and animates sift-down. */
    void perform_extract_root() {
        if (slots.empty()) {
            this->enqueueStatus("El Heap esta vacio.");
            return;
        }
        std::string rootStr = formatValue(slots[0].data);
        this->enqueueStatus("Extrayendo raiz (" + rootStr + ")...");
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[0].treeVisual.get(), slots[0].cellVisual.get(), sf::Color(243, 156, 18), 0.35f));

        if (slots.size() == 1) {
            this->enqueueCommand(std::make_unique<FadeOutCommand>(slots[0].treeVisual.get(), 0.28f));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, rootStr]() -> bool {
                if (!slots.empty()) slots.pop_back();
                this->setStatus("Extraida raiz " + rootStr + ". Heap vacio.");
                return true;
            }, 0.3f));
            return;
        }

        size_t lastIdx = slots.size() - 1;
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[lastIdx].treeVisual.get(), slots[lastIdx].cellVisual.get(), sf::Color(241, 196, 15), 0.3f));

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, rootStr]() -> bool {
            if (slots.size() > 1) {
                swap_slots(0, slots.size() - 1);
                slots.pop_back();
                refresh_all_labels();
                this->setStatus("Reemplazada raiz " + rootStr + " por ultimo elemento. Aplicando Sift-Down...");
                schedule_sift_down(0);
            }
            return true;
        }, 0.45f));
    }

    /** @brief Removes an arbitrary value by swapping with the tail and restoring heap order. */
    void perform_remove_value(T value) {
        if (slots.empty()) {
            this->enqueueStatus("El Heap esta vacio.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " para eliminar...");
        for (size_t i = 0; i < slots.size(); ++i) {
            this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                slots[i].treeVisual.get(), slots[i].cellVisual.get(), sf::Color(243, 156, 18), 0.25f));
            if (this->isEqual(slots[i].data, value)) {
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, i, vStr]() -> bool {
                    if (i >= slots.size()) return false;
                    if (i == slots.size() - 1) {
                        slots.pop_back();
                        this->setStatus("Eliminado " + vStr + " del final del Heap.");
                        return true;
                    }
                    swap_slots(i, slots.size() - 1);
                    slots.pop_back();
                    refresh_all_labels();
                    this->setStatus("Eliminado " + vStr + ", rebalanceando en [" + std::to_string(i) + "]...");
                    if (i > 0 && hasHigherPriority(slots[i].data, slots[(i - 1) / 2].data)) {
                        schedule_sift_up(i);
                    } else {
                        schedule_sift_down(i);
                    }
                    return true;
                }, 0.45f));
                return;
            }
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado en el Heap.");
    }

    /** @brief Highlights the root element without removing it. */
    void perform_peek() {
        if (slots.empty()) {
            this->enqueueStatus("El Heap esta vacio.");
            return;
        }
        std::string rootStr = formatValue(slots[0].data);
        this->enqueueStatus(std::string("Peek ") + (isMinHeap ? "Min = " : "Max = ") + rootStr);
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[0].treeVisual.get(), slots[0].cellVisual.get(), sf::Color(46, 204, 113), 0.55f));
    }

    /** @brief Scans heap slots sequentially to locate @p value. */
    void perform_search(T value) {
        if (slots.empty()) {
            this->enqueueStatus("El Heap esta vacio.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " en el Heap...");
        for (size_t i = 0; i < slots.size(); ++i) {
            this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                slots[i].treeVisual.get(), slots[i].cellVisual.get(), sf::Color(26, 188, 156), 0.24f));
            if (this->isEqual(slots[i].data, value)) {
                this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                    slots[i].treeVisual.get(), slots[i].cellVisual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + vStr + " en indice [" + std::to_string(i) + "]!");
                return;
            }
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

    /** @brief Computes Reingold-Tilford tree positions and aligns the contiguous array strip below. */
    void update_positions() {
        if (slots.empty()) return;
        float centerX = 780.f;
        float startY = 100.f;
        int maxDepth = 0;

        auto getLeft = [&](int idx) -> int {
            size_t l = 2 * static_cast<size_t>(idx) + 1;
            return (l < slots.size()) ? static_cast<int>(l) : -1;
        };
        auto getRight = [&](int idx) -> int {
            size_t r = 2 * static_cast<size_t>(idx) + 2;
            return (r < slots.size()) ? static_cast<int>(r) : -1;
        };

        TreeLayout::computeTidyLayout<int>(
            0, -1, getLeft, getRight,
            [&](int idx, sf::Vector2f pos, int depth) {
                maxDepth = std::max(maxDepth, depth);
                if (slots[static_cast<size_t>(idx)].treeVisual) {
                    slots[static_cast<size_t>(idx)].treeVisual->setTargetPosition(pos);
                }
            },
            centerX, startY, hSpacing, vSpacing);

        float cellSpacing = 70.f;
        float arrayY = std::max(460.f, startY + (maxDepth + 1) * vSpacing + 80.f);
        float totalW = static_cast<float>(slots.size() - 1) * cellSpacing;
        float arrayStartX = centerX - totalW * 0.5f;
        for (size_t i = 0; i < slots.size(); ++i) {
            if (slots[i].cellVisual) {
                slots[i].cellVisual->setTargetPosition({arrayStartX + static_cast<float>(i) * cellSpacing, arrayY});
            }
        }
    }

    bool is_moving() const {
        for (const auto& s : slots) {
            if (s.treeVisual && s.treeVisual->isMoving()) return true;
            if (s.cellVisual && s.cellVisual->isMoving()) return true;
        }
        return false;
    }

protected:
    void applyNodeColor(sf::Color c) override {
        for (auto& s : slots) {
            if (s.treeVisual) s.treeVisual->setBaseColor(c);
            if (s.cellVisual) s.cellVisual->setBaseColor(c);
        }
    }

public:
    size_t getSize() const { return slots.size(); }
    bool getIsMinHeap() const { return isMinHeap; }
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

    /** @brief Constructs an empty BinaryHeap (default Min-Heap) using @p f for labels. */
    explicit BinaryHeap(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(26, 155, 130);
    }

    ~BinaryHeap() override { clear(); }

    void syncLayoutImmediate() override {
        update_positions();
        for (auto& s : slots) {
            if (s.treeVisual) s.treeVisual->update(10.f);
            if (s.cellVisual) s.cellVisual->update(10.f);
        }
    }

    std::string serializeExtraConfig() const override {
        return isMinHeap ? "MIN" : "MAX";
    }

    void applyExtraConfig(const std::string& cfg) override {
        if (cfg == "MAX") isMinHeap = false;
        else if (cfg == "MIN") isMinHeap = true;
    }

    /** @brief Switches between Min-Heap and Max-Heap and re-heapifies existing elements bottom-up. */
    void setMinHeap(bool minMode) {
        if (isMinHeap == minMode) return;
        this->enqueueOperation([this, minMode]() {
            isMinHeap = minMode;
            if (!slots.empty()) {
                for (int i = static_cast<int>(slots.size()) / 2 - 1; i >= 0; --i) {
                    sift_down_immediate(static_cast<size_t>(i));
                }
                refresh_all_labels();
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, minMode]() -> bool {
                this->setStatus(minMode ? "Cambiado a Min-Heap (re-heapificado)." : "Cambiado a Max-Heap (re-heapificado).");
                return !slots.empty();
            }, 0.45f));
        });
    }

    /** @brief Enqueues animated insertion and sift-up restoration. */
    void insert(T value) override {
        this->enqueueOperation([this, value]() { perform_insert(value); });
    }

    /** @brief Inserts @p value synchronously with immediate sift-up. */
    void insertImmediate(T value) override {
        size_t idx = slots.size();
        push_slot(value, false);
        sift_up_immediate(idx);
        refresh_all_labels();
    }

    /** @brief Exports stored values in level-order (backing array order). */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        out.reserve(slots.size());
        for (const auto& s : slots) out.push_back(formatValue(s.data));
        return out;
    }

    /** @brief Enqueues removal of the first slot matching @p value. */
    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove_value(value); });
    }

    /** @brief Enqueues extraction of the root (Min or Max element) with sift-down. */
    void extractRoot() {
        this->enqueueOperation([this]() { perform_extract_root(); });
    }

    /** @brief Enqueues a highlight of the root element without modifying the heap. */
    void peek() {
        this->enqueueOperation([this]() { perform_peek(); });
    }

    /** @brief Enqueues an animated linear scan for @p value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    /** @brief Empties the heap and discards pending commands. */
    void clear() override {
        this->clearQueues();
        slots.clear();
        this->setStatus("Binary Heap limpiado.");
    }

    /** @brief Advances node tweens and drains queued operations when settled. */
    void update(float dt) override {
        for (auto& s : slots) {
            if (s.treeVisual) s.treeVisual->update(dt);
            if (s.cellVisual) s.cellVisual->update(dt);
        }
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    /** @brief Renders the tree edges/nodes, Min/Max root badge, and contiguous array strip. */
    void draw(sf::RenderWindow& window) override {
        update_positions();

        std::string modeBanner = isMinHeap ? "MIN-HEAP (Padre <= Hijos)" : "MAX-HEAP (Padre >= Hijos)";
        sf::Text topTitle(font, modeBanner + "  |  Elementos: " + std::to_string(slots.size()), 18);
        sf::FloatRect ttb = topTitle.getLocalBounds();
        topTitle.setOrigin({ttb.position.x + ttb.size.x / 2.f, ttb.position.y + ttb.size.y / 2.f});
        topTitle.setPosition({780.f, 30.f});
        topTitle.setFillColor(sf::Color(175, 235, 220));
        window.draw(topTitle);

        if (slots.empty()) return;

        for (size_t i = 0; i < slots.size(); ++i) {
            size_t l = 2 * i + 1;
            size_t r = 2 * i + 2;
            if (l < slots.size() && slots[l].treeVisual && slots[l].treeVisual->getOpacity() > 0) {
                DrawUtils::drawTreeEdge(window, slots[i].treeVisual->getPosition(), slots[l].treeVisual->getPosition(), slots[l].treeVisual->getOpacity());
            }
            if (r < slots.size() && slots[r].treeVisual && slots[r].treeVisual->getOpacity() > 0) {
                DrawUtils::drawTreeEdge(window, slots[i].treeVisual->getPosition(), slots[r].treeVisual->getPosition(), slots[r].treeVisual->getOpacity());
            }
        }

        for (const auto& s : slots) {
            if (s.treeVisual && s.treeVisual->getOpacity() > 0) {
                window.draw(*s.treeVisual);
            }
        }

        if (slots[0].treeVisual && slots[0].treeVisual->getOpacity() > 0) {
            DrawUtils::drawTag(window, slots[0].treeVisual->getPosition() + sf::Vector2f(0.f, -50.f),
                               isMinHeap ? "MIN [0]" : "MAX [0]", font, this->nodeColor, slots[0].treeVisual->getOpacity());
        }

        if (slots[0].cellVisual) {
            float arrayY = slots[0].cellVisual->getPosition().y;
            sf::Text title(font, "Arreglo Contiguo  (padre = (i-1)/2 | izq = 2i+1 | der = 2i+2)", 15);
            sf::FloatRect tb = title.getLocalBounds();
            title.setOrigin({tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f});
            title.setPosition({780.f, arrayY - 46.f});
            title.setFillColor(sf::Color(180, 220, 210));
            window.draw(title);
        }

        for (const auto& s : slots) {
            if (s.cellVisual) window.draw(*s.cellVisual);
        }
    }
};
