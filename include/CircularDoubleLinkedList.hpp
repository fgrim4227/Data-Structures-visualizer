#pragma once
#include "Data_Structure.hpp"
#include "DoubleLinkedList.hpp"
#include "VisualNode.hpp"
#include "DrawUtils.hpp"
#include <memory>
#include <cmath>

template <typename T>
class CircularDoubleLinkedList : public DataStructure<T> {
private:
    std::shared_ptr<DLLNode<T>> centinel;
    const sf::Font& font;

    int count_nodes() const {
        int n = 1; // Incluye siempre el centinela
        auto curr = centinel->next;
        while (curr != centinel && curr != nullptr) {
            n++;
            curr = curr->next;
        }
        return n;
    }

    // Sentido antihorario comenzando desde las 12 en punto (-PI/2)
    void update_positions_circular(std::shared_ptr<DLLNode<T>> node, float cx, float cy, float R, int N, int i) {
        if (!node || (i > 0 && node == centinel)) return;
        if (N == 1) {
            node->visual.setTargetPosition({cx, cy});
            return;
        }
        constexpr float PI = 3.14159265358979f;
        float theta = -PI / 2.f - static_cast<float>(i) * (2.f * PI / static_cast<float>(N));
        node->visual.setTargetPosition(sf::Vector2f(cx + R * std::cos(theta), cy + R * std::sin(theta)));
        update_positions_circular(node->next, cx, cy, R, N, i + 1);
    }

    void internal_draw_circular(sf::RenderWindow& window, std::shared_ptr<DLLNode<T>> node, int i, int N) {
        if (!node || (i > 0 && node == centinel)) return;

        if (N == 1) {
            // Cuando la lista está vacía, el centinela apunta a sí mismo (auto-ciclo)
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

    bool is_list_moving(std::shared_ptr<DLLNode<T>> node, int i) const {
        if (!node || (i > 0 && node == centinel)) return false;
        if (node->visual.isMoving()) return true;
        return is_list_moving(node->next, i + 1);
    }

    void perform_push_back(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " al final del anillo...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, sf::Color(230, 126, 34));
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
        this->enqueueStatus("Insertado " + std::to_string(value) + " (antihorario).");
    }

    void perform_push_front(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " despues de CENT...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, sf::Color(230, 126, 34));
        newNode->visual.setOpacity(0);
        newNode->visual.setSpawnPosition(centinel->visual.getPosition());

        auto first_node = centinel->next;
        newNode->next = first_node;
        newNode->prev = centinel;
        first_node->prev = newNode;
        centinel->next = newNode;

        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.4f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " al frente.");
    }

    void perform_pop_front() {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista circular esta vacia.");
            return;
        }
        auto target = centinel->next;
        T val = target->data;
        this->enqueueStatus("Eliminando primer nodo (" + std::to_string(val) + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, val]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado " + std::to_string(val) + " del frente.");
            return true;
        }, 0.45f));
    }

    void perform_pop_back() {
        if (centinel->prev == centinel) {
            this->enqueueStatus("La lista circular esta vacia.");
            return;
        }
        auto target = centinel->prev;
        T val = target->data;
        this->enqueueStatus("Eliminando ultimo nodo (" + std::to_string(val) + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, val]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado " + std::to_string(val) + " del final.");
            return true;
        }, 0.45f));
    }

    void perform_remove(T value) {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista circular esta vacia.");
            return;
        }
        this->enqueueStatus("Buscando " + std::to_string(value) + " en el anillo...");
        auto current_node = centinel->next;
        while (current_node != centinel) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(243, 156, 18), 0.26f));
            if (current_node->data == value) {
                this->enqueueCommand(std::make_unique<FadeOutCommand>(&current_node->visual, 0.25f));
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, current_node, value]() -> bool {
                    auto prev_node = current_node->prev;
                    auto next_node = current_node->next;
                    prev_node->next = next_node;
                    next_node->prev = prev_node;
                    this->setStatus("Eliminado " + std::to_string(value) + ".");
                    return true;
                }, 0.45f));
                return;
            }
            current_node = current_node->next;
        }
        this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
    }

public:
    CircularDoubleLinkedList(const sf::Font& f) : font(f) {
        centinel = std::make_shared<DLLNode<T>>(T(), font, sf::Color(185, 95, 20));
        centinel->visual.setOpacity(255);
        centinel->visual.setString("CENT");
        centinel->visual.setSubString("head/tail");
        centinel->visual.setSpawnPosition(sf::Vector2f(760.f, 360.f));
        centinel->next = centinel;
        centinel->prev = centinel;
    }
    ~CircularDoubleLinkedList() override { clear(); }

    void insert(T value) override { push_back(value); }
    void push_back(T value) { this->enqueueOperation([this, value]() { perform_push_back(value); }); }
    void push_front(T value) { this->enqueueOperation([this, value]() { perform_push_front(value); }); }
    void pop_front() { this->enqueueOperation([this]() { perform_pop_front(); }); }
    void pop_back() { this->enqueueOperation([this]() { perform_pop_back(); }); }

    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove(value); });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + " en el anillo...");
            auto current_node = centinel->next;
            int idx = 0;
            while (current_node != centinel) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(26, 188, 156), 0.26f));
                if (current_node->data == value) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + std::to_string(value) + " en nodo #" + std::to_string(idx + 1) + "!");
                    return;
                }
                current_node = current_node->next;
                idx++;
            }
            this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
        });
    }

    void clear() override {
        this->clearQueues();
        centinel->next = centinel;
        centinel->prev = centinel;
        this->setStatus("Lista Circular limpiada (solo CENT).");
    }

    void update_animations_circular(std::shared_ptr<DLLNode<T>> node, float dt, int i) {
        if (!node || (i > 0 && node == centinel)) return;
        node->visual.update(dt);
        update_animations_circular(node->next, dt, i + 1);
    }
    
    void update(float dt) override {
        update_animations_circular(centinel, dt, 0);
        if (!is_list_moving(centinel, 0)) {
            this->processNextOperationIfIdle();
        }
    }
    
    void draw(sf::RenderWindow& window) override {
        int N = count_nodes();
        float R = std::min(290.f, 105.f + static_cast<float>(N) * 18.f);
        update_positions_circular(centinel, 760.f, 370.f, R, N, 0);

        sf::Text header(font, "Lista Doblemente Enlazada Circular (Sentido Antihorario)  |  Nodos: " + std::to_string(N - 1), 16);
        sf::FloatRect hb = header.getLocalBounds();
        header.setOrigin({hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f});
        header.setPosition({760.f, 36.f});
        header.setFillColor(sf::Color(245, 205, 155));
        window.draw(header);

        internal_draw_circular(window, centinel, 0, N);
    }
};
