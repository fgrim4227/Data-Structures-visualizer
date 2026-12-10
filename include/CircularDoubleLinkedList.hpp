/**
 * @file CircularDoubleLinkedList.hpp
 * @brief Visualized circular doubly linked list with a visible CENT sentinel arranged on a ring.
 *
 * Implements the DataStructure<T> interface reusing DLLNode<T>. Unlike
 * DoubleLinkedList, the sentinel node ("CENT") is rendered at 12 o'clock and
 * all nodes are distributed counter-clockwise around a circle; when empty,
 * CENT displays a self-loop indicating next == prev == CENT.
 */
#pragma once
#include "Data_Structure.hpp"
#include "DoubleLinkedList.hpp"
#include "VisualNode.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <memory>
#include <cmath>

/**
 * @brief Animated circular doubly linked list with a visible sentinel and ring layout.
 * @tparam T Element value type stored in the list.
 */
template <typename T>
class CircularDoubleLinkedList : public DataStructure<T> {
private:
    std::shared_ptr<DLLNode<T>> centinel;
    const sf::Font& font;

    /** @brief Counts total nodes in the ring, including the visible CENT sentinel (minimum 1). */
    int count_nodes() const {
        int n = 1;
        auto curr = centinel->next;
        while (curr != centinel && curr != nullptr) {
            n++;
            curr = curr->next;
        }
        return n;
    }

    /**
     * @brief Recursively places all @p N ring nodes counter-clockwise on a circle of radius @p R.
     * @param node Current node being positioned (starts at @c centinel with i = 0).
     * @param cx Circle center X coordinate.
     * @param cy Circle center Y coordinate.
     * @param R Ring radius in pixels.
     * @param N Total number of nodes including CENT.
     * @param i Zero-based angular index along the ring.
     */
    void update_positions_circular(std::shared_ptr<DLLNode<T>> node, float cx, float cy, float R, int N, int i) {
        if (!node || (i > 0 && node == centinel)) return;
        if (N == 1) {
            node->visual.setTargetPosition({cx, cy});
            return;
        }
        constexpr float PI = 3.14159265358979f;
        // SFML's Y-axis points downward, so theta = -PI/2 is 12 o'clock and subtracting
        // 2*PI/N per step advances counter-clockwise around the ring.
        float theta = -PI / 2.f - static_cast<float>(i) * (2.f * PI / static_cast<float>(N));
        node->visual.setTargetPosition(sf::Vector2f(cx + R * std::cos(theta), cy + R * std::sin(theta)));
        update_positions_circular(node->next, cx, cy, R, N, i + 1);
    }

    /** @brief Recursively draws ring edges (or CENT's self-loop when empty) and node visuals. */
    void internal_draw_circular(sf::RenderWindow& window, std::shared_ptr<DLLNode<T>> node, int i, int N) {
        if (!node || (i > 0 && node == centinel)) return;

        // When only CENT exists (N == 1), draw a self-loop illustrating next = prev = CENT.
        if (N == 1) {
            DrawUtils::drawSelfLoop(window, node->visual.getPosition(), 36.f, sf::Color(245, 195, 110, 220));
            window.draw(node->visual);
            DrawUtils::drawTag(window, node->visual.getPosition() + sf::Vector2f(0.f, 58.f), "next = CENT | prev = CENT", font, sf::Color(180, 100, 25));
            return;
        }

        if (node->next && node->next->visual.getOpacity() > 0 && node->visual.getOpacity() > 0) {
            std::uint8_t a = std::min(node->visual.getOpacity(), node->next->visual.getOpacity());
            DrawUtils::drawDoubleArrow(window, node->visual.getPosition(), node->next->visual.getPosition(),
                                       sf::Color(255, 215, 130, a), sf::Color(160, 215, 255, a), 34.f, 8.f);
        }

        internal_draw_circular(window, node->next, i + 1, N);
        if (node->visual.getOpacity() > 0) {
            window.draw(node->visual);
        }
    }

    /** @brief Returns true if any node in the ring (including CENT) is currently moving. */
    bool is_list_moving(std::shared_ptr<DLLNode<T>> node, int i) const {
        if (!node || (i > 0 && node == centinel)) return false;
        if (node->visual.isMoving()) return true;
        return is_list_moving(node->next, i + 1);
    }

    /** @brief Inserts a new node before CENT at the end of the ring and animates its arrival. */
    void perform_push_back(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " al final del anillo...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, this->nodeColor);
        newNode->visual.setOpacity(0);
        newNode->visual.setSpawnPosition(centinel->visual.getPosition());

        auto current = centinel->next;
        while (current != centinel) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(231, 76, 60), 0.2f));
            current = current->next;
        }

        auto last_node = centinel->prev;
        last_node->next = newNode;
        newNode->prev = last_node;
        newNode->next = centinel;
        centinel->prev = newNode;

        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.4f));
        this->enqueueStatus("Insertado " + vStr + " (antihorario).");
    }

    /** @brief Inserts a new node immediately after CENT and animates its arrival. */
    void perform_push_front(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " despues de CENT...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, this->nodeColor);
        newNode->visual.setOpacity(0);
        newNode->visual.setSpawnPosition(centinel->visual.getPosition());

        auto first_node = centinel->next;
        newNode->next = first_node;
        newNode->prev = centinel;
        first_node->prev = newNode;
        centinel->next = newNode;

        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.4f));
        this->enqueueStatus("Insertado " + vStr + " al frente.");
    }

    /** @brief Highlights, fades out, and unlinks the first data node (centinel->next). */
    void perform_pop_front() {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista circular esta vacia.");
            return;
        }
        auto target = centinel->next;
        std::string vStr = formatValue(target->data);
        this->enqueueStatus("Eliminando primer nodo (" + vStr + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, vStr]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado " + vStr + " del frente.");
            return true;
        }, 0.45f));
    }

    /** @brief Highlights, fades out, and unlinks the last data node (centinel->prev). */
    void perform_pop_back() {
        if (centinel->prev == centinel) {
            this->enqueueStatus("La lista circular esta vacia.");
            return;
        }
        auto target = centinel->prev;
        std::string vStr = formatValue(target->data);
        this->enqueueStatus("Eliminando ultimo nodo (" + vStr + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, vStr]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado " + vStr + " del final.");
            return true;
        }, 0.45f));
    }

    /** @brief Walks the ring to find and unlink the first data node matching @p value. */
    void perform_remove(T value) {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista circular esta vacia.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " en el anillo...");
        auto current_node = centinel->next;
        while (current_node != centinel) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(243, 156, 18), 0.26f));
            if (current_node->data == value) {
                this->enqueueCommand(std::make_unique<FadeOutCommand>(&current_node->visual, 0.25f));
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, current_node, vStr]() -> bool {
                    auto prev_node = current_node->prev;
                    auto next_node = current_node->next;
                    prev_node->next = next_node;
                    next_node->prev = prev_node;
                    this->setStatus("Eliminado " + vStr + ".");
                    return true;
                }, 0.45f));
                return;
            }
            current_node = current_node->next;
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

protected:
    /** @brief Darkens nodeColor slightly for the CENT sentinel so it stays distinct. */
    static sf::Color sentinelColorFor(sf::Color c) {
        return sf::Color(
            static_cast<std::uint8_t>(c.r * 0.72f),
            static_cast<std::uint8_t>(c.g * 0.72f),
            static_cast<std::uint8_t>(c.b * 0.72f)
        );
    }

    void applyNodeColor(sf::Color c) override {
        if (centinel) centinel->visual.setBaseColor(sentinelColorFor(c));
        auto curr = centinel->next;
        while (curr && curr != centinel) {
            curr->visual.setBaseColor(c);
            curr = curr->next;
        }
    }

public:
    /** @brief Initializes an empty ring containing only the visible CENT sentinel node. */
    CircularDoubleLinkedList(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(230, 126, 34);
        centinel = std::make_shared<DLLNode<T>>(T(), font, sentinelColorFor(this->nodeColor));
        centinel->visual.setOpacity(255);
        centinel->visual.setString("CENT");
        centinel->visual.setSubString("head/tail");
        centinel->visual.setSpawnPosition(sf::Vector2f(780.f, 370.f));
        centinel->next = centinel;
        centinel->prev = centinel;
    }

    void syncLayoutImmediate() override {
        int N = count_nodes();
        float R = std::min(290.f, 105.f + static_cast<float>(N) * 18.f);
        update_positions_circular(centinel, 780.f, 370.f, R, N, 0);
        update_animations_circular(centinel, 10.f, 0);
    }

    ~CircularDoubleLinkedList() override { clear(); }

    /** @brief Maps generic DataStructure::insert to push_back. */
    void insert(T value) override { push_back(value); }

    /** @brief Immediately appends a node before CENT without animation. */
    void insertImmediate(T value) override {
        auto newNode = std::make_shared<DLLNode<T>>(value, font, this->nodeColor);
        auto last_node = centinel->prev;
        last_node->next = newNode;
        newNode->prev = last_node;
        newNode->next = centinel;
        centinel->prev = newNode;
    }

    /** @brief Exports all data node values (excluding CENT) in ring order as formatted strings. */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        auto curr = centinel->next;
        while (curr && curr != centinel) { out.push_back(formatValue(curr->data)); curr = curr->next; }
        return out;
    }

    /** @brief Enqueues an append operation at the end of the ring. */
    void push_back(T value) { this->enqueueOperation([this, value]() { perform_push_back(value); }); }

    /** @brief Enqueues an insertion immediately after CENT. */
    void push_front(T value) { this->enqueueOperation([this, value]() { perform_push_front(value); }); }

    /** @brief Enqueues removal of the first data node after CENT. */
    void pop_front() { this->enqueueOperation([this]() { perform_pop_front(); }); }

    /** @brief Enqueues removal of the last data node before CENT. */
    void pop_back() { this->enqueueOperation([this]() { perform_pop_back(); }); }

    /** @brief Enqueues removal of the first data node matching @p value. */
    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove(value); });
    }

    /** @brief Enqueues a traversal around the ring searching for @p value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + " en el anillo...");
            auto current_node = centinel->next;
            int idx = 0;
            while (current_node != centinel) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(26, 188, 156), 0.26f));
                if (current_node->data == value) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + vStr + " en nodo #" + std::to_string(idx + 1) + "!");
                    return;
                }
                current_node = current_node->next;
                idx++;
            }
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
        });
    }

    /** @brief Breaks all shared_ptr cycles on data nodes and restores CENT to a self-loop. */
    void clear() override {
        this->clearQueues();
        if (centinel) {
            // Explicitly break next/prev links so shared_ptr reference cycles do not leak memory.
            auto curr = centinel->next;
            while (curr && curr != centinel) {
                auto nxt = curr->next;
                curr->next = nullptr;
                curr->prev = nullptr;
                curr = nxt;
            }
            centinel->next = centinel;
            centinel->prev = centinel;
        }
        this->setStatus("Lista Circular limpiada (solo CENT).");
    }

    /** @brief Recursively advances VisualNode animations for CENT and all data nodes. */
    void update_animations_circular(std::shared_ptr<DLLNode<T>> node, float dt, int i) {
        if (!node || (i > 0 && node == centinel)) return;
        node->visual.update(dt);
        update_animations_circular(node->next, dt, i + 1);
    }
    
    /** @brief Updates ring animations and dispatches the next queued operation when settled. */
    void update(float dt) override {
        update_animations_circular(centinel, dt, 0);
        // Gate the next queued operation until the ring layout finishes interpolating.
        if (!is_list_moving(centinel, 0)) {
            this->processNextOperationIfIdle();
        }
    }
    
    /** @brief Computes dynamic ring radius, updates circular positions, and renders the ring. */
    void draw(sf::RenderWindow& window) override {
        int N = count_nodes();
        float R = std::min(290.f, 105.f + static_cast<float>(N) * 18.f);
        update_positions_circular(centinel, 780.f, 370.f, R, N, 0);

        sf::Text header(font, "Lista Doblemente Enlazada Circular (Sentido Antihorario)  |  Nodos: " + std::to_string(N - 1), 16);
        sf::FloatRect hb = header.getLocalBounds();
        header.setOrigin({hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f});
        header.setPosition({780.f, 36.f});
        header.setFillColor(sf::Color(245, 205, 155));
        window.draw(header);

        internal_draw_circular(window, centinel, 0, N);
    }
};
