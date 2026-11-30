#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include <deque>
#include <memory>
#include <string>

template <typename T>
class Queue : public DataStructure<T> {
private:
    struct QueueItem {
        T data;
        std::unique_ptr<VisualNode> visual;
    };

    std::deque<QueueItem> items;
    const sf::Font& font;

    float startX = 430.f;
    float centerY = 340.f;
    float itemW = 76.f;
    float itemH = 58.f;
    float spacing = 92.f;

    sf::Vector2f slotPosition(size_t index) const {
        return {startX + static_cast<float>(index) * spacing, centerY};
    }

    void update_positions() {
        for (size_t i = 0; i < items.size(); ++i) {
            items[i].visual->setTargetPosition(slotPosition(i));
        }
    }

    void perform_enqueue(T value) {
        this->enqueueStatus("Enqueue " + std::to_string(value) + " por REAR...");
        QueueItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(std::to_string(value), font, sf::Vector2f(itemW, itemH), sf::Color(41, 128, 185));
        sf::Vector2f target = slotPosition(items.size());
        item.visual->setSpawnPosition({target.x + 110.f, target.y});
        item.visual->setTargetPosition(target);
        item.visual->setOpacity(0);
        VisualNode* ptr = item.visual.get();
        items.push_back(std::move(item));

        this->enqueueCommand(std::make_unique<FadeInCommand>(ptr, 0.35f));
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(ptr, sf::Color(46, 204, 113), 0.25f));
        this->enqueueStatus("Enqueue " + std::to_string(value) + " completado. Tamano: " + std::to_string(items.size()));
    }

    void perform_dequeue() {
        if (items.empty()) {
            this->enqueueStatus("Queue Underflow: la cola esta vacia.");
            return;
        }
        T frontVal = items.front().data;
        VisualNode* frontVis = items.front().visual.get();
        this->enqueueStatus("Dequeue " + std::to_string(frontVal) + " desde FRONT...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(frontVis, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<ActionCommand>([frontVis]() {
            if (frontVis) frontVis->setTargetPosition(frontVis->getPosition() + sf::Vector2f(-110.f, 0.f));
        }, 0.0f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(frontVis, 0.32f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, frontVal]() -> bool {
            if (!items.empty()) items.pop_front();
            update_positions();
            this->setStatus("Dequeue " + std::to_string(frontVal) + " completado. Tamano: " + std::to_string(items.size()));
            return true;
        }, 0.4f));
    }

    void perform_peek() {
        if (items.empty()) {
            this->enqueueStatus("La cola esta vacia.");
            return;
        }
        T frontVal = items.front().data;
        this->enqueueStatus("Front = " + std::to_string(frontVal));
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items.front().visual.get(), sf::Color(46, 204, 113), 0.55f));
    }

    void perform_search(T value) {
        if (items.empty()) {
            this->enqueueStatus("La cola esta vacia.");
            return;
        }
        this->enqueueStatus("Buscando " + std::to_string(value) + " desde FRONT hacia REAR...");
        for (size_t i = 0; i < items.size(); ++i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(26, 188, 156), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + std::to_string(value) + " en posicion " + std::to_string(i) + "!");
                return;
            }
        }
        this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
    }

    bool is_moving() const {
        for (const auto& item : items) {
            if (item.visual && item.visual->isMoving()) return true;
        }
        return false;
    }

public:
    size_t getSize() const { return items.size(); }

    Queue(const sf::Font& f) : font(f) {}
    ~Queue() override { clear(); }

    void insert(T value) override { enqueue(value); }
    void enqueue(T value) {
        this->enqueueOperation([this, value]() { perform_enqueue(value); });
    }

    void remove(T /*value*/) override { dequeue(); }
    void dequeue() {
        this->enqueueOperation([this]() { perform_dequeue(); });
    }

    void peek() {
        this->enqueueOperation([this]() { perform_peek(); });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    void clear() override {
        this->clearQueues();
        items.clear();
        this->setStatus("Cola limpiada.");
    }

    void update(float dt) override {
        for (auto& item : items) {
            if (item.visual) item.visual->update(dt);
        }
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    void draw(sf::RenderWindow& window) override {
        update_positions();

        float channelLeft = startX - itemW / 2.f - 24.f;
        float channelW = std::max(540.f, static_cast<float>(items.size()) * spacing + 40.f);
        float topY = centerY - itemH / 2.f - 14.f;
        float bottomY = centerY + itemH / 2.f + 14.f;

        // Fondo sutil del riel FIFO
        sf::RectangleShape bg({channelW, bottomY - topY});
        bg.setPosition({channelLeft, topY});
        bg.setFillColor(sf::Color(30, 34, 46, 150));
        window.draw(bg);

        // Riel superior e inferior (abierto en ambos extremos)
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
                float offsetY = (items.size() == 1) ? -58.f : (bottomY - rp.y + 34.f);
                DrawUtils::drawTag(window, {rp.x, rp.y + offsetY}, "REAR", font, sf::Color(41, 128, 185), rearNode->getOpacity());
            }
        }
    }
};
