/**
 * @file DynamicArray.hpp
 * @brief Visualized contiguous dynamic array with capacity doubling and indexed shifts.
 *
 * Implements the DataStructure<T> interface to demonstrate how dynamic arrays
 * separate logical size from allocated capacity, grow geometrically (2x) when
 * full, and shift elements on middle insertions or deletions.
 */
#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <vector>
#include <memory>
#include <string>

/**
 * @brief Animated contiguous dynamic array supporting push_back, indexed insert/remove, and linear search.
 * @tparam T Element value type stored in the array.
 */
template <typename T>
class DynamicArray : public DataStructure<T> {
private:
    /** @brief Pairs a stored value with its corresponding on-screen VisualNode. */
    struct ArrayItem {
        T data;
        std::unique_ptr<VisualNode> visual;
    };

    std::vector<ArrayItem> items;
    size_t capacity = 4;
    const sf::Font& font;

    /** @brief Updates the "[i]" index sub-labels on all visual cells after a shift. */
    void refresh_indices() {
        for (size_t i = 0; i < items.size(); ++i) {
            items[i].visual->setSubString("[" + std::to_string(i) + "]");
        }
    }

    /** @brief Doubles the simulated capacity when size reaches capacity. */
    void ensure_capacity() {
        if (items.size() >= capacity) {
            capacity *= 2;
            this->setStatus("Capacidad llena: redimensionado a " + std::to_string(capacity) + " espacios.");
        }
    }

    /** @brief Appends a value at the end of the array and queues its fade-in/highlight animation. */
    void perform_push_back(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " al final (push_back)...");
        ensure_capacity();
        ArrayItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(vStr, font, sf::Vector2f(76.f, 56.f), this->nodeColor);
        item.visual->setSubString("[" + std::to_string(items.size()) + "]");
        item.visual->setOpacity(0);
        VisualNode* rawPtr = item.visual.get();
        items.push_back(std::move(item));

        this->enqueueCommand(std::make_unique<FadeInCommand>(rawPtr, 0.35f));
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(rawPtr, sf::Color(46, 204, 113), 0.25f));
        this->enqueueStatus("Insertado " + vStr + " en indice [" + std::to_string(items.size() - 1) + "].");
    }

    /**
     * @brief Inserts a value at the given index, animating the right-shift of trailing elements.
     * @param index Target zero-based insertion index in [0, size].
     * @param value Value to insert.
     */
    void perform_insert_at(int index, T value) {
        std::string vStr = formatValue(value);
        if (index < 0 || static_cast<size_t>(index) > items.size()) {
            this->enqueueStatus("Indice invalido (" + std::to_string(index) + "). Rango: 0.." + std::to_string(items.size()));
            return;
        }
        if (static_cast<size_t>(index) == items.size()) {
            perform_push_back(value);
            return;
        }

        // Highlight elements from back to index to visualize the right-to-left shift order.
        this->enqueueStatus("Desplazando elementos desde [" + std::to_string(index) + "] hacia la derecha...");
        for (int i = static_cast<int>(items.size()) - 1; i >= index; --i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(241, 196, 15), 0.2f));
        }

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, index, value, vStr]() -> bool {
            ensure_capacity();
            ArrayItem item;
            item.data = value;
            item.visual = std::make_unique<VisualNode>(vStr, font, sf::Vector2f(76.f, 56.f), this->nodeColor);
            item.visual->setOpacity(255);
            items.insert(items.begin() + index, std::move(item));
            refresh_indices();
            this->setStatus("Insertado " + vStr + " en indice [" + std::to_string(index) + "].");
            return true;
        }, 0.45f));
    }

    /**
     * @brief Removes the element at the given index and compacts trailing elements left.
     * @param index Target zero-based index in [0, size - 1].
     */
    void perform_remove_at(int index) {
        if (index < 0 || static_cast<size_t>(index) >= items.size()) {
            this->enqueueStatus("Indice invalido (" + std::to_string(index) + ").");
            return;
        }
        std::string vStr = formatValue(items[index].data);
        this->enqueueStatus("Eliminando elemento " + vStr + " en [" + std::to_string(index) + "]...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[index].visual.get(), sf::Color(243, 156, 18), 0.35f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(items[index].visual.get(), 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, index, vStr]() -> bool {
            if (static_cast<size_t>(index) < items.size()) {
                items.erase(items.begin() + index);
                refresh_indices();
                this->setStatus("Eliminado " + vStr + " y compactado el arreglo.");
            }
            return true;
        }, 0.45f));
    }

    /** @brief Linearly scans for the first occurrence of value and removes it if found. */
    void perform_remove_value(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " para eliminar...");
        for (size_t i = 0; i < items.size(); ++i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(243, 156, 18), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<FadeOutCommand>(items[i].visual.get(), 0.25f));
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, i, vStr]() -> bool {
                    if (i < items.size()) {
                        items.erase(items.begin() + i);
                        refresh_indices();
                        this->setStatus("Eliminado " + vStr + " de indice [" + std::to_string(i) + "].");
                    }
                    return true;
                }, 0.45f));
                return;
            }
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

    /** @brief Performs an animated linear search from index 0 to size - 1. */
    void perform_search(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Busqueda lineal de " + vStr + "...");
        for (size_t i = 0; i < items.size(); ++i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(26, 188, 156), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + vStr + " en indice [" + std::to_string(i) + "]!");
                return;
            }
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

    /** @brief Computes centered target coordinates for all occupied array slots. */
    void update_positions() {
        float cellStep = 86.f;
        float totalW = (static_cast<float>(capacity) - 1.f) * cellStep;
        float startX = 780.f - totalW / 2.f;
        float y = 340.f;

        for (size_t i = 0; i < items.size(); ++i) {
            items[i].visual->setTargetPosition({startX + i * cellStep, y});
        }
    }

    /** @brief Returns true if any visual cell is still interpolating toward its target position. */
    bool is_moving() const {
        for (const auto& item : items) {
            if (item.visual && item.visual->isMoving()) return true;
        }
        return false;
    }

protected:
    void applyNodeColor(sf::Color c) override {
        for (auto& item : items) {
            if (item.visual) item.visual->setBaseColor(c);
        }
    }

public:
    size_t getSize() const { return items.size(); }
    size_t getCapacity() const { return capacity; }

    /** @brief Constructs an empty dynamic array with an initial capacity of 4 slots. */
    DynamicArray(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(22, 160, 133);
    }

    void syncLayoutImmediate() override {
        update_positions();
        for (auto& item : items) {
            if (item.visual) item.visual->update(10.f);
        }
    }

    ~DynamicArray() override { clear(); }

    /** @brief Enqueues a push_back operation for the given value. */
    void insert(T value) override {
        this->enqueueOperation([this, value]() { perform_push_back(value); });
    }

    /** @brief Immediately appends a value without animation (used for bulk loading/type conversion). */
    void insertImmediate(T value) override {
        ensure_capacity();
        ArrayItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(formatValue(value), font, sf::Vector2f(76.f, 56.f), this->nodeColor);
        item.visual->setSubString("[" + std::to_string(items.size()) + "]");
        items.push_back(std::move(item));
    }

    /** @brief Exports all stored elements in index order as formatted strings. */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        for (const auto& item : items) out.push_back(formatValue(item.data));
        return out;
    }

    /** @brief Enqueues an indexed insertion with right-shift animation. */
    void insert_at(int index, T value) {
        this->enqueueOperation([this, index, value]() { perform_insert_at(index, value); });
    }

    /** @brief Enqueues removal of the element at the specified index. */
    void remove_at(int index) {
        this->enqueueOperation([this, index]() { perform_remove_at(index); });
    }

    /** @brief Enqueues removal of the last element in the array. */
    void pop_back() {
        this->enqueueOperation([this]() {
            if (items.empty()) {
                this->enqueueStatus("El arreglo esta vacio.");
                return;
            }
            perform_remove_at(static_cast<int>(items.size()) - 1);
        });
    }

    /** @brief Enqueues removal of the first element matching value. */
    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove_value(value); });
    }

    /** @brief Enqueues a linear search animation for value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    /** @brief Clears all elements, resets capacity to 4, and discards pending operations. */
    void clear() override {
        this->clearQueues();
        items.clear();
        capacity = 4;
        this->setStatus("Arreglo limpiado (capacidad reiniciada a 4).");
    }

    /** @brief Advances cell animations and triggers the next queued operation once settled. */
    void update(float dt) override {
        for (auto& item : items) {
            if (item.visual) item.visual->update(dt);
        }
        // Gate the next queued operation until shifting/interpolating cells settle.
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    /** @brief Renders the size/capacity header, empty capacity slots, and occupied array cells. */
    void draw(sf::RenderWindow& window) override {
        update_positions();

        float cellStep = 86.f;
        float totalW = (static_cast<float>(capacity) - 1.f) * cellStep;
        float startX = 780.f - totalW / 2.f;
        float y = 340.f;

        sf::Text info(font, "Arreglo Dinamico Contiguo  |  Size: " + std::to_string(items.size()) + "  |  Capacity: " + std::to_string(capacity), 17);
        sf::FloatRect ib = info.getLocalBounds();
        info.setOrigin({ib.position.x + ib.size.x / 2.f, ib.position.y + ib.size.y / 2.f});
        info.setPosition({780.f, y - 85.f});
        info.setFillColor(sf::Color(175, 225, 215));
        window.draw(info);

        // Draw all capacity slots (occupied and free) to make unused reserved memory visible.
        for (size_t i = 0; i < capacity; ++i) {
            sf::Vector2f pos(startX + i * cellStep, y);
            sf::RectangleShape slotRect({76.f, 56.f});
            slotRect.setOrigin({38.f, 28.f});
            slotRect.setPosition(pos);
            slotRect.setFillColor(sf::Color(32, 36, 48));
            slotRect.setOutlineThickness(2.f);
            slotRect.setOutlineColor(sf::Color(70, 82, 104));
            window.draw(slotRect);

            if (i >= items.size()) {
                sf::Text idxTxt(font, "[" + std::to_string(i) + "]", 12);
                sf::FloatRect b = idxTxt.getLocalBounds();
                idxTxt.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
                idxTxt.setPosition({pos.x, pos.y + 42.f});
                idxTxt.setFillColor(sf::Color(120, 130, 150));
                window.draw(idxTxt);
            }
        }

        for (const auto& item : items) {
            if (item.visual && item.visual->getOpacity() > 0) {
                window.draw(*item.visual);
            }
        }
    }
};
