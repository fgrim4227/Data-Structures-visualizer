/**
 * @file Stack.hpp
 * @brief Visualized LIFO (Last-In, First-Out) stack rendered inside a vertical container.
 *
 * Implements the DataStructure<T> interface using an underlying std::vector.
 * Elements drop into the top of an open-ended vertical bucket with a dynamic
 * TOP indicator arrow pointing to the active element.
 */
#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <vector>
#include <memory>
#include <string>

/**
 * @brief Animated LIFO stack supporting push, pop, peek, and top-down search.
 * @tparam T Element value type stored in the stack.
 */
template <typename T>
class Stack : public DataStructure<T> {
private:
    /** @brief Pairs a stack value with its rendered VisualNode block. */
    struct StackItem {
        T data;
        std::unique_ptr<VisualNode> visual;
    };

    std::vector<StackItem> items;
    const sf::Font& font;

    float baseX = 780.f;
    float baseY = 580.f;
    float itemH = 54.f;
    float itemW = 148.f;
    float gap = 8.f;

    /** @brief Computes the screen center of stack level @p index (0 is the bottom). */
    sf::Vector2f slotPosition(size_t index) const {
        return {baseX, baseY - static_cast<float>(index) * (itemH + gap) - itemH / 2.f};
    }

    /** @brief Spawns a new block above the stack and animates it dropping into TOP. */
    void perform_push(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Push " + vStr + " al tope (TOP)...");
        StackItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(vStr, font, sf::Vector2f(itemW, itemH), this->nodeColor);
        sf::Vector2f target = slotPosition(items.size());
        // Spawn above the target slot so the element visually drops into the container.
        item.visual->setSpawnPosition({target.x, target.y - 110.f});
        item.visual->setTargetPosition(target);
        item.visual->setOpacity(0);
        VisualNode* ptr = item.visual.get();
        items.push_back(std::move(item));

        this->enqueueCommand(std::make_unique<FadeInCommand>(ptr, 0.35f));
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(ptr, sf::Color(46, 204, 113), 0.25f));
        this->enqueueStatus("Push " + vStr + " completado. Tamano: " + std::to_string(items.size()));
    }

    /** @brief Highlights, lifts upward, fades out, and removes the TOP element. */
    void perform_pop() {
        if (items.empty()) {
            this->enqueueStatus("Stack Underflow: la pila esta vacia.");
            return;
        }
        std::string vStr = formatValue(items.back().data);
        VisualNode* topVis = items.back().visual.get();
        this->enqueueStatus("Pop " + vStr + " desde TOP...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(topVis, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<ActionCommand>([topVis]() {
            if (topVis) topVis->setTargetPosition(topVis->getPosition() + sf::Vector2f(0.f, -110.f));
        }, 0.0f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(topVis, 0.32f));
        this->enqueueCommand(std::make_unique<ActionCommand>([this, vStr]() {
            if (!items.empty()) items.pop_back();
            this->setStatus("Pop " + vStr + " completado. Tamano: " + std::to_string(items.size()));
        }, 0.0f));
    }

    /** @brief Highlights the current TOP element without removing it. */
    void perform_peek() {
        if (items.empty()) {
            this->enqueueStatus("La pila esta vacia.");
            return;
        }
        std::string vStr = formatValue(items.back().data);
        this->enqueueStatus("Peek TOP = " + vStr);
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items.back().visual.get(), sf::Color(46, 204, 113), 0.55f));
    }

    /** @brief Scans linearly from TOP down to the base to locate @p value. */
    void perform_search(T value) {
        if (items.empty()) {
            this->enqueueStatus("La pila esta vacia.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " desde TOP hacia abajo...");
        for (int i = static_cast<int>(items.size()) - 1; i >= 0; --i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(26, 188, 156), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + vStr + " (profundidad " + std::to_string(items.size() - 1 - i) + " desde TOP)!");
                return;
            }
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado en la pila.");
    }

    /** @brief Returns true if any stack block is still moving toward its target slot. */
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

    /** @brief Constructs an empty stack bound to the given SFML font. */
    Stack(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(192, 57, 43);
    }

    void syncLayoutImmediate() override {
        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i].visual) {
                items[i].visual->setTargetPosition(slotPosition(i));
                items[i].visual->update(10.f);
            }
        }
    }

    ~Stack() override { clear(); }

    /** @brief Maps generic DataStructure::insert to LIFO push. */
    void insert(T value) override { push(value); }

    /** @brief Enqueues a push operation onto the top of the stack. */
    void push(T value) {
        this->enqueueOperation([this, value]() { perform_push(value); });
    }

    /** @brief Immediately pushes a value without animation (used for bulk loading/type conversion). */
    void insertImmediate(T value) override {
        StackItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(formatValue(value), font, sf::Vector2f(itemW, itemH), this->nodeColor);
        item.visual->setSpawnPosition(slotPosition(items.size()));
        items.push_back(std::move(item));
    }

    /** @brief Exports elements from bottom to top as formatted strings. */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        for (const auto& item : items) out.push_back(formatValue(item.data));
        return out;
    }

    /** @brief Maps generic DataStructure::remove to LIFO pop (ignoring the value argument). */
    void remove(T /*value*/) override { pop(); }

    /** @brief Enqueues a pop operation removing the top element. */
    void pop() {
        this->enqueueOperation([this]() { perform_pop(); });
    }

    /** @brief Enqueues a peek operation highlighting the top element. */
    void peek() {
        this->enqueueOperation([this]() { perform_peek(); });
    }

    /** @brief Enqueues a top-down linear search for @p value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    /** @brief Empties the stack and cancels any queued animations. */
    void clear() override {
        this->clearQueues();
        items.clear();
        this->setStatus("Pila limpiada.");
    }

    /** @brief Updates block animations and dispatches the next queued operation when idle. */
    void update(float dt) override {
        for (auto& item : items) {
            if (item.visual) item.visual->update(dt);
        }
        // Wait until pushing/popping blocks finish moving before starting the next operation.
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    /** @brief Draws the vertical U-shaped container walls, all stack items, and the TOP indicator. */
    void draw(sf::RenderWindow& window) override {
        float containerH = std::max(340.f, static_cast<float>(items.size() + 1) * (itemH + gap) + 30.f);
        float wallXLeft = baseX - itemW / 2.f - 14.f;
        float wallXRight = baseX + itemW / 2.f + 14.f;
        float wallTop = baseY - containerH;

        sf::RectangleShape bg({wallXRight - wallXLeft, containerH + 8.f});
        bg.setPosition({wallXLeft, wallTop});
        bg.setFillColor(sf::Color(30, 34, 46, 160));
        window.draw(bg);

        sf::Color wallColor(160, 175, 200);
        sf::RectangleShape leftWall({4.f, containerH + 10.f});
        leftWall.setPosition({wallXLeft - 2.f, wallTop});
        leftWall.setFillColor(wallColor);
        window.draw(leftWall);

        sf::RectangleShape rightWall({4.f, containerH + 10.f});
        rightWall.setPosition({wallXRight - 2.f, wallTop});
        rightWall.setFillColor(wallColor);
        window.draw(rightWall);

        sf::RectangleShape bottomWall({wallXRight - wallXLeft + 4.f, 5.f});
        bottomWall.setPosition({wallXLeft - 2.f, baseY + 6.f});
        bottomWall.setFillColor(wallColor);
        window.draw(bottomWall);

        sf::Text title(font, "PILA (LIFO)  |  Elementos: " + std::to_string(items.size()), 17);
        sf::FloatRect tb = title.getLocalBounds();
        title.setOrigin({tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f});
        title.setPosition({baseX, baseY + 34.f});
        title.setFillColor(sf::Color(235, 175, 170));
        window.draw(title);

        for (size_t i = 0; i < items.size(); ++i) {
            if (items[i].visual && items[i].visual->getOpacity() > 0) {
                window.draw(*items[i].visual);
            }
        }

        if (!items.empty() && items.back().visual && items.back().visual->getOpacity() > 0) {
            sf::Vector2f topPos = items.back().visual->getPosition();
            sf::Vector2f tagPos(wallXRight + 78.f, topPos.y);
            DrawUtils::drawArrow(window, tagPos + sf::Vector2f(-30.f, 0.f), topPos + sf::Vector2f(itemW / 2.f + 4.f, 0.f), sf::Color(241, 196, 15, items.back().visual->getOpacity()), 0.f, 0.f, 9.f);
            DrawUtils::drawTag(window, tagPos, "TOP", font, this->nodeColor, items.back().visual->getOpacity());
        }
    }
};
