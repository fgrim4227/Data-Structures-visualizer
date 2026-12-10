#pragma once
/**
 * @file BSTArray.hpp
 * @brief Array-backed Binary Search Tree (2i+1 / 2i+2 indexing) with dual tree and memory-strip rendering.
 */
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include "TreeLayout.hpp"
#include <vector>
#include <memory>
#include <algorithm>
#include <string>

/**
 * @brief Binary Search Tree stored in a contiguous array using implicit heap-style indexing.
 *
 * The root lives at index 0; for any node at index i, its left child is at 2*i + 1
 * and its right child is at 2*i + 2. Both the logical tree and the underlying
 * contiguous array cells are rendered and highlighted simultaneously.
 *
 * @tparam T Comparable value type managed by DataStructure<T>.
 */
template <typename T>
class BSTArray : public DataStructure<T> {
private:
    static constexpr size_t MAX_SLOTS = 127; // 2^7 - 1 slots (maximum depth of 7 levels).

    /**
     * @brief One index in the backing array, pairing logical occupancy with tree and cell visuals.
     */
    struct Slot {
        bool occupied = false;
        T data{};
        std::unique_ptr<VisualNode> treeVisual;
        std::unique_ptr<VisualNode> cellVisual;
    };

    std::vector<Slot> slots;
    const sf::Font& font;
    float hSpacing = 74.f;
    float vSpacing = 88.f;

    /**
     * @brief Grows the backing vector to at least @p needed slots, initializing empty cell visuals.
     */
    void ensure_size(size_t needed) {
        while (slots.size() < needed) {
            size_t idx = slots.size();
            Slot s;
            s.occupied = false;
            s.cellVisual = std::make_unique<VisualNode>("-", font, sf::Vector2f(58.f, 44.f), sf::Color(42, 48, 62));
            s.cellVisual->setSubString("[" + std::to_string(idx) + "]");
            slots.push_back(std::move(s));
        }
    }

    /**
     * @brief Returns the highest occupied array index (used to trim trailing empty cells in the view).
     */
    size_t last_occupied_index() const {
        for (int i = static_cast<int>(slots.size()) - 1; i >= 0; --i) {
            if (slots[i].occupied) return static_cast<size_t>(i);
        }
        return 0;
    }

    bool has_any_node() const {
        return !slots.empty() && slots[0].occupied;
    }

    /**
     * @brief Populates slot @p idx with @p value and creates/updates its tree and array-cell visuals.
     */
    void occupy_slot(size_t idx, const T& value, bool startInvisible) {
        ensure_size(idx + 1);
        std::string vStr = formatValue(value);
        slots[idx].occupied = true;
        slots[idx].data = value;
        slots[idx].treeVisual = std::make_unique<VisualNode>(vStr, font, 34.f, this->nodeColor);
        slots[idx].treeVisual->setSubString("[" + std::to_string(idx) + "]");
        if (startInvisible) slots[idx].treeVisual->setOpacity(0);

        slots[idx].cellVisual->setString(vStr);
        slots[idx].cellVisual->setBaseColor(this->nodeColor);
    }

    /**
     * @brief Marks slot @p idx empty, destroys its tree visual, and resets its array cell to "-".
     */
    void vacate_slot(size_t idx) {
        if (idx >= slots.size()) return;
        slots[idx].occupied = false;
        slots[idx].treeVisual.reset();
        slots[idx].cellVisual->setString("-");
        slots[idx].cellVisual->setBaseColor(sf::Color(42, 48, 62));
    }

    /**
     * @brief Snapshots a subtree rooted at @p srcIdx remapped onto @p destIdx, preserving 2i+1 / 2i+2 relations.
     */
    void collect_subtree(size_t srcIdx, size_t destIdx, std::vector<std::pair<size_t, T>>& out) {
        if (srcIdx >= slots.size() || !slots[srcIdx].occupied) return;
        out.push_back({destIdx, slots[srcIdx].data});
        collect_subtree(2 * srcIdx + 1, 2 * destIdx + 1, out);
        collect_subtree(2 * srcIdx + 2, 2 * destIdx + 2, out);
    }

    /**
     * @brief Recursively vacates all occupied slots in the subtree rooted at @p idx.
     */
    void clear_subtree(size_t idx) {
        if (idx >= slots.size() || !slots[idx].occupied) return;
        clear_subtree(2 * idx + 1);
        clear_subtree(2 * idx + 2);
        vacate_slot(idx);
    }

    /**
     * @brief Deletes the node at @p idx, relocating child subtrees so 2i+1 / 2i+2 indexing stays valid.
     */
    void delete_at_index_immediate(size_t idx) {
        if (idx >= slots.size() || !slots[idx].occupied) return;
        size_t leftIdx = 2 * idx + 1;
        size_t rightIdx = 2 * idx + 2;
        bool hasLeft = (leftIdx < slots.size() && slots[leftIdx].occupied);
        bool hasRight = (rightIdx < slots.size() && slots[rightIdx].occupied);

        if (!hasLeft && !hasRight) {
            vacate_slot(idx);
        } else if (hasLeft && !hasRight) {
            // Pull the entire left subtree up to idx; collect first so writes do not overwrite unread slots.
            std::vector<std::pair<size_t, T>> moved;
            collect_subtree(leftIdx, idx, moved);
            clear_subtree(idx);
            for (const auto& [newIdx, val] : moved) occupy_slot(newIdx, val, false);
        } else if (!hasLeft && hasRight) {
            // Pull the entire right subtree up to idx.
            std::vector<std::pair<size_t, T>> moved;
            collect_subtree(rightIdx, idx, moved);
            clear_subtree(idx);
            for (const auto& [newIdx, val] : moved) occupy_slot(newIdx, val, false);
        } else {
            // Two children: replace with in-order successor (leftmost node of right subtree) and delete it.
            size_t succIdx = rightIdx;
            while (2 * succIdx + 1 < slots.size() && slots[2 * succIdx + 1].occupied) {
                succIdx = 2 * succIdx + 1;
            }
            T succVal = slots[succIdx].data;
            slots[idx].data = succVal;
            slots[idx].treeVisual->setString(formatValue(succVal));
            slots[idx].cellVisual->setString(formatValue(succVal));
            delete_at_index_immediate(succIdx);
        }
    }

    /**
     * @brief Animates insertion by stepping through 2i+1 / 2i+2 indices with dual highlights.
     */
    void perform_insert(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " en BST Array...");
        size_t idx = 0;
        while (idx < MAX_SLOTS && idx < slots.size() && slots[idx].occupied) {
            if (this->isEqual(slots[idx].data, value)) {
                this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                    slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + vStr + " ya existe en [" + std::to_string(idx) + "].");
                return;
            }
            this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(231, 76, 60), 0.28f));
            idx = this->isLess(value, slots[idx].data) ? (2 * idx + 1) : (2 * idx + 2);
        }

        if (idx >= MAX_SLOTS) {
            this->enqueueStatus("Profundidad maxima (7 niveles) alcanzada para indice " + std::to_string(idx) + ".");
            return;
        }

        occupy_slot(idx, value, true);
        this->enqueueCommand(std::make_unique<FadeInCommand>(slots[idx].treeVisual.get(), 0.38f));
        this->enqueueCommand(std::make_unique<DualHighlightCommand>(
            slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(46, 204, 113), 0.3f));
        this->enqueueStatus("Insertado " + vStr + " en indice [" + std::to_string(idx) + "].");
    }

    /**
     * @brief Highlights the search path to @p value and schedules index-preserving deletion.
     */
    void perform_delete(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " para eliminar...");
        size_t idx = 0;
        bool found = false;
        while (idx < slots.size() && slots[idx].occupied) {
            this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(243, 156, 18), 0.28f));
            if (this->isEqual(value, slots[idx].data)) {
                found = true;
                break;
            }
            idx = this->isLess(value, slots[idx].data) ? (2 * idx + 1) : (2 * idx + 2);
        }

        if (!found) {
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
            return;
        }

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, idx, vStr]() -> bool {
            delete_at_index_immediate(idx);
            this->setStatus("Eliminado " + vStr + " del indice [" + std::to_string(idx) + "].");
            return true;
        }, 0.45f));
    }

    /**
     * @brief Animates a binary search across array indices with synchronized tree/cell highlights.
     */
    void perform_search(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + "...");
        size_t idx = 0;
        while (idx < slots.size() && slots[idx].occupied) {
            this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(26, 188, 156), 0.28f));
            if (this->isEqual(value, slots[idx].data)) {
                this->enqueueCommand(std::make_unique<DualHighlightCommand>(
                    slots[idx].treeVisual.get(), slots[idx].cellVisual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + vStr + " en indice [" + std::to_string(idx) + "]!");
                return;
            }
            idx = this->isLess(value, slots[idx].data) ? (2 * idx + 1) : (2 * idx + 2);
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

    /**
     * @brief Positions the tree view via Reingold-Tilford tidy layout and centers the array strip below it.
     */
    void update_positions() {
        float centerX = 780.f;
        float startY = 95.f;
        int maxDepth = 0;

        if (has_any_node()) {
            auto getLeft = [&](int idx) -> int {
                size_t l = 2 * static_cast<size_t>(idx) + 1;
                return (l < slots.size() && slots[l].occupied) ? static_cast<int>(l) : -1;
            };
            auto getRight = [&](int idx) -> int {
                size_t r = 2 * static_cast<size_t>(idx) + 2;
                return (r < slots.size() && slots[r].occupied) ? static_cast<int>(r) : -1;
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
        }

        // Place the contiguous memory strip cleanly beneath the deepest tree level.
        size_t visibleCount = has_any_node() ? (last_occupied_index() + 1) : 0;
        if (visibleCount > 0) {
            float cellSpacing = 66.f;
            float arrayY = std::max(460.f, startY + (maxDepth + 1) * vSpacing + 80.f);
            float totalWidth = (visibleCount - 1) * cellSpacing;
            float arrayStartX = centerX - totalWidth / 2.f;
            for (size_t i = 0; i < visibleCount; ++i) {
                if (slots[i].cellVisual) {
                    slots[i].cellVisual->setTargetPosition({arrayStartX + i * cellSpacing, arrayY});
                }
            }
        }
    }

protected:
    void applyNodeColor(sf::Color c) override {
        for (auto& s : slots) {
            if (s.occupied) {
                if (s.treeVisual) s.treeVisual->setBaseColor(c);
                if (s.cellVisual) s.cellVisual->setBaseColor(c);
            }
        }
    }

    /**
     * @brief Returns true if any tree node visual is still gliding to its target position.
     */
    bool is_moving() const {
        for (const auto& s : slots) {
            if (s.treeVisual && s.treeVisual->isMoving()) return true;
        }
        return false;
    }

public:
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

    /**
     * @brief Constructs an empty array-backed BST using @p f for labels.
     */
    BSTArray(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(39, 174, 96);
    }

    void syncLayoutImmediate() override {
        update_positions();
        for (auto& s : slots) {
            if (s.treeVisual) s.treeVisual->update(10.f);
            if (s.cellVisual) s.cellVisual->update(10.f);
        }
    }

    /**
     * @brief Releases all slots and queued commands.
     */
    ~BSTArray() override { clear(); }

    /**
     * @brief Enqueues an animated insertion of @p value.
     */
    void insert(T value) override {
        this->enqueueOperation([this, value]() { perform_insert(value); });
    }

    /**
     * @brief Inserts @p value synchronously without animation (used for bulk loading).
     */
    void insertImmediate(T value) override {
        size_t idx = 0;
        while (idx < MAX_SLOTS && idx < slots.size() && slots[idx].occupied) {
            if (this->isEqual(slots[idx].data, value)) return;
            idx = this->isLess(value, slots[idx].data) ? (2 * idx + 1) : (2 * idx + 2);
        }
        if (idx < MAX_SLOTS) occupy_slot(idx, value, false);
    }

    /**
     * @brief Exports occupied values in array order (which is inherently level-order).
     */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        for (const auto& s : slots) {
            if (s.occupied) out.push_back(formatValue(s.data));
        }
        return out;
    }

    /**
     * @brief Enqueues an animated deletion of @p value.
     */
    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_delete(value); });
    }

    /**
     * @brief Enqueues an animated search for @p value.
     */
    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    /**
     * @brief Cancels pending animations and clears all backing array slots.
     */
    void clear() override {
        this->clearQueues();
        slots.clear();
        this->setStatus("BST Array limpiado.");
    }

    /**
     * @brief Advances tree and cell animations and starts the next queued operation once settled.
     */
    void update(float dt) override {
        for (auto& s : slots) {
            if (s.treeVisual) s.treeVisual->update(dt);
            if (s.cellVisual) s.cellVisual->update(dt);
        }
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    /**
     * @brief Renders the tree view (edges, nodes, ROOT [0] tag) and the contiguous array strip below it.
     */
    void draw(sf::RenderWindow& window) override {
        update_positions();
        if (!has_any_node()) return;

        size_t visibleCount = last_occupied_index() + 1;

        for (size_t i = 0; i < visibleCount; ++i) {
            if (!slots[i].occupied || !slots[i].treeVisual) continue;
            size_t l = 2 * i + 1;
            size_t r = 2 * i + 2;
            if (l < visibleCount && slots[l].occupied && slots[l].treeVisual && slots[l].treeVisual->getOpacity() > 0) {
                DrawUtils::drawTreeEdge(window, slots[i].treeVisual->getPosition(), slots[l].treeVisual->getPosition(), slots[l].treeVisual->getOpacity());
            }
            if (r < visibleCount && slots[r].occupied && slots[r].treeVisual && slots[r].treeVisual->getOpacity() > 0) {
                DrawUtils::drawTreeEdge(window, slots[i].treeVisual->getPosition(), slots[r].treeVisual->getPosition(), slots[r].treeVisual->getOpacity());
            }
        }

        for (size_t i = 0; i < visibleCount; ++i) {
            if (slots[i].occupied && slots[i].treeVisual && slots[i].treeVisual->getOpacity() > 0) {
                window.draw(*slots[i].treeVisual);
            }
        }

        if (slots[0].treeVisual && slots[0].treeVisual->getOpacity() > 0) {
            DrawUtils::drawTag(window, slots[0].treeVisual->getPosition() + sf::Vector2f(0.f, -50.f), "ROOT [0]", font, this->nodeColor, slots[0].treeVisual->getOpacity());
        }

        if (slots[0].cellVisual) {
            float arrayY = slots[0].cellVisual->getPosition().y;
            sf::Text title(font, "Memoria Contigua (Arreglo: hijo izq = 2i+1, hijo der = 2i+2)", 15);
            sf::FloatRect tb = title.getLocalBounds();
            title.setOrigin({tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f});
            title.setPosition({780.f, arrayY - 46.f});
            title.setFillColor(sf::Color(180, 210, 200));
            window.draw(title);
        }

        for (size_t i = 0; i < visibleCount; ++i) {
            if (slots[i].cellVisual) {
                window.draw(*slots[i].cellVisual);
            }
        }
    }
};
