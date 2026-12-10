/**
 * @file Queue.hpp
 * @brief Visualized FIFO (First-In, First-Out) queue rendered along a horizontal rail.
 *
 * Implements the DataStructure<T> interface backed by std::deque for O(1)
 * push_back and pop_front. Elements enter from REAR on the right and exit
 * from FRONT on the left, with dynamic FRONT and REAR tags.
 */
#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <deque>
#include <memory>
#include <string>

/**
 * @brief Animated FIFO queue supporting enqueue, dequeue, peek, and front-to-rear search.
 * @tparam T Element value type stored in the queue.
 */
template <typename T>
class Queue : public DataStructure<T> {
private:
    /** @brief Pairs a queued value with its rendered VisualNode. */
    struct QueueItem {
        T data;
        std::unique_ptr<VisualNode> visual;
    };

    std::deque<QueueItem> items;
    const sf::Font& font;

    float startX = 450.f;
    float centerY = 340.f;
    float itemW = 82.f;
    float itemH = 58.f;
    float spacing = 98.f;

    /** @brief Computes the screen center of queue slot @p index (0 is FRONT). */
    sf::Vector2f slotPosition(size_t index) const {
        return {startX + static_cast<float>(index) * spacing, centerY};
    }

    /** @brief Updates target positions for all queued elements so they slide forward after dequeue. */
    void update_positions() {
        for (size_t i = 0; i < items.size(); ++i) {
            items[i].visual->setTargetPosition(slotPosition(i));
        }
    }

    /** @brief Spawns a new element to the right of REAR and animates it sliding into the rail. */
    void perform_enqueue(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Enqueue " + vStr + " por REAR...");
        QueueItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(vStr, font, sf::Vector2f(itemW, itemH), this->nodeColor);
        sf::Vector2f target = slotPosition(items.size());
        // Spawn to the right of the target slot so the element visually enters from REAR.
        item.visual->setSpawnPosition({target.x + 110.f, target.y});
        item.visual->setTargetPosition(target);
        item.visual->setOpacity(0);
        VisualNode* ptr = item.visual.get();
        items.push_back(std::move(item));

        this->enqueueCommand(std::make_unique<FadeInCommand>(ptr, 0.35f));
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(ptr, sf::Color(46, 204, 113), 0.25f));
        this->enqueueStatus("Enqueue " + vStr + " completado. Tamano: " + std::to_string(items.size()));
    }

    /** @brief Highlights, slides out to the left, fades out, and removes the FRONT element. */
    void perform_dequeue() {
        if (items.empty()) {
            this->enqueueStatus("Queue Underflow: la cola esta vacia.");
            return;
        }
        std::string vStr = formatValue(items.front().data);
        VisualNode* frontVis = items.front().visual.get();
        this->enqueueStatus("Dequeue " + vStr + " desde FRONT...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(frontVis, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<ActionCommand>([frontVis]() {
            if (frontVis) frontVis->setTargetPosition(frontVis->getPosition() + sf::Vector2f(-110.f, 0.f));
        }, 0.0f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(frontVis, 0.32f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, vStr]() -> bool {
            if (!items.empty()) items.pop_front();
            update_positions();
            this->setStatus("Dequeue " + vStr + " completado. Tamano: " + std::to_string(items.size()));
            return true;
        }, 0.4f));
    }

    /** @brief Highlights the current FRONT element without removing it. */
    void perform_peek() {
        if (items.empty()) {
            this->enqueueStatus("La cola esta vacia.");
            return;
        }
        std::string vStr = formatValue(items.front().data);
        this->enqueueStatus("Front = " + vStr);
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items.front().visual.get(), sf::Color(46, 204, 113), 0.55f));
    }

    /** @brief Scans linearly from FRONT to REAR to locate @p value. */
    void perform_search(T value) {
        if (items.empty()) {
            this->enqueueStatus("La cola esta vacia.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " desde FRONT hacia REAR...");
        for (size_t i = 0; i < items.size(); ++i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(26, 188, 156), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + vStr + " en posicion " + std::to_string(i) + "!");
                return;
            }
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

    /** @brief Returns true if any queued element is still interpolating to its slot. */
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

    /** @brief Constructs an empty queue bound to the given SFML font. */
    Queue(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(41, 128, 185);
    }

    void syncLayoutImmediate() override {
        update_positions();
        for (auto& item : items) {
            if (item.visual) item.visual->update(10.f);
        }
    }

    ~Queue() override { clear(); }

    /** @brief Maps generic DataStructure::insert to FIFO enqueue. */
    void insert(T value) override { enqueue(value); }

    /** @brief Enqueues an element at REAR. */
    void enqueue(T value) {
        this->enqueueOperation([this, value]() { perform_enqueue(value); });
    }

    /** @brief Immediately appends a value without animation (used for bulk loading/type conversion). */
    void insertImmediate(T value) override {
        QueueItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(formatValue(value), font, sf::Vector2f(itemW, itemH), this->nodeColor);
        item.visual->setSpawnPosition(slotPosition(items.size()));
        items.push_back(std::move(item));
    }

    /** @brief Exports elements from FRONT to REAR as formatted strings. */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        for (const auto& item : items) out.push_back(formatValue(item.data));
        return out;
    }

    /** @brief Maps generic DataStructure::remove to FIFO dequeue (ignoring the value argument). */
    void remove(T /*value*/) override { dequeue(); }

    /** @brief Enqueues a dequeue operation removing the FRONT element. */
    void dequeue() {
        this->enqueueOperation([this]() { perform_dequeue(); });
    }

    /** @brief Enqueues a peek operation highlighting the FRONT element. */
    void peek() {
        this->enqueueOperation([this]() { perform_peek(); });
    }

    /** @brief Enqueues a front-to-rear linear search for @p value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    /** @brief Empties the queue and cancels any queued animations. */
    void clear() override {
        this->clearQueues();
        items.clear();
        this->setStatus("Cola limpiada.");
    }

    /** @brief Updates node animations and dispatches the next queued operation when idle. */
    void update(float dt) override {
        for (auto& item : items) {
            if (item.visual) item.visual->update(dt);
        }
        // Gate the next queued operation until sliding elements settle into their slots.
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    /** @brief Renders the horizontal queue channel, connecting arrows, elements, and FRONT/REAR tags. */
    void draw(sf::RenderWindow& window) override {
        update_positions();

        float channelLeft = startX - itemW / 2.f - 24.f;
        float channelW = std::max(540.f, static_cast<float>(items.size()) * spacing + 40.f);
        float topY = centerY - itemH / 2.f - 14.f;
        float bottomY = centerY + itemH / 2.f + 14.f;

        sf::RectangleShape bg({channelW, bottomY - topY});
        bg.setPosition({channelLeft, topY});
        bg.setFillColor(sf::Color(30, 34, 46, 150));
        window.draw(bg);

        sf::Color railColor(160, 175, 200);
        sf::RectangleShape topRail({channelW, 4.f});
        topRail.setPosition({channelLeft, topY - 2.f});
        topRail.setFillColor(railColor);
        window.draw(topRail);

        sf::RectangleShape bottomRail({channelW, 4.f});
        bottomRail.setPosition({channelLeft, bottomY - 2.f});
        bottomRail.setFillColor(railColor);
        window.draw(bottomRail);

        sf::Text title(font, "COLA (FIFO)  |  Elementos: " + std::to_string(items.size()) + "   (Salida <- FRONT ... REAR <- Entrada)", 16);
        title.setPosition({channelLeft, topY - 46.f});
        title.setFillColor(sf::Color(175, 210, 240));
        window.draw(title);

        for (size_t i = 0; i < items.size(); ++i) {
            if (i + 1 < items.size() && items[i + 1].visual->getOpacity() > 0 && items[i].visual->getOpacity() > 0) {
                DrawUtils::drawArrow(window, items[i].visual->getPosition(), items[i + 1].visual->getPosition(),
                                     sf::Color(170, 195, 225, items[i + 1].visual->getOpacity()), itemW / 2.f + 2.f, itemW / 2.f + 4.f, 7.f);
            }
            if (items[i].visual && items[i].visual->getOpacity() > 0) {
                window.draw(*items[i].visual);
            }
        }

        if (!items.empty()) {
            auto& frontNode = items.front().visual;
            auto& rearNode = items.back().visual;
            if (frontNode->getOpacity() > 0) {
                sf::Vector2f fp = frontNode->getPosition();
                DrawUtils::drawTag(window, {fp.x, bottomY + 34.f}, "FRONT", font, sf::Color(46, 204, 113), frontNode->getOpacity());
            }
            if (rearNode->getOpacity() > 0) {
                sf::Vector2f rp = rearNode->getPosition();
                // Place REAR above the single node when FRONT and REAR coincide to avoid tag overlap.
                float offsetY = (items.size() == 1) ? -58.f : (bottomY - rp.y + 34.f);
                DrawUtils::drawTag(window, {rp.x, rp.y + offsetY}, "REAR", font, this->nodeColor, rearNode->getOpacity());
            }
        }
    }
};
