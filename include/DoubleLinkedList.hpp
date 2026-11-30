#pragma once
#include "Data_Structure.hpp"
#include "VisualNode.hpp"
#include "DrawUtils.hpp"
#include <memory>

template <typename T>
struct DLLNode {
    T data;
    std::shared_ptr<DLLNode<T>> next = nullptr;
    std::shared_ptr<DLLNode<T>> prev = nullptr;
    VisualNode visual;

    DLLNode(T val, const sf::Font& font, sf::Color col = sf::Color(155, 89, 182)) 
        : data(val), visual(std::to_string(val), font, 34.f, col) {}
};

template <typename T>
class DoubleLinkedList : public DataStructure<T> {
private:
    std::shared_ptr<DLLNode<T>> centinel;
    const sf::Font& font;

    void update_positions(std::shared_ptr<DLLNode<T>> node, float x, float y) {
        if (!node || node == centinel) return;
        node->visual.setTargetPosition(sf::Vector2f(x, y));
        update_positions(node->next, x + 145.f, y);
    }

    void internal_draw(sf::RenderWindow& window, std::shared_ptr<DLLNode<T>> node) {
        if (!node || node == centinel) return;

        // Tierra izquierda (NULL) para el primer nodo (prev == centinel)
        if (node->prev == centinel && node->visual.getOpacity() > 0) {
            sf::Vector2f p = node->visual.getPosition();
            DrawUtils::drawGroundSymbol(window, p, p + sf::Vector2f(-85.f, 0.f), font, node->visual.getOpacity(), 34.f);
        }

        if (node->next && node->next != centinel) {
            if (node->next->visual.getOpacity() > 0 && node->visual.getOpacity() > 0) {
                std::uint8_t a = std::min(node->visual.getOpacity(), node->next->visual.getOpacity());
                DrawUtils::drawDoubleArrow(window, node->visual.getPosition(), node->next->visual.getPosition(),
                                           sf::Color(160, 220, 255, a), sf::Color(240, 180, 255, a), 34.f, 8.f);
            }
        } else if (node->next == centinel && node->visual.getOpacity() > 0) {
            sf::Vector2f p = node->visual.getPosition();
            DrawUtils::drawGroundSymbol(window, p, p + sf::Vector2f(85.f, 0.f), font, node->visual.getOpacity(), 34.f);
        }

        internal_draw(window, node->next);
        if (node->visual.getOpacity() > 0) {
            window.draw(node->visual);
        }
    }

    bool is_list_moving(std::shared_ptr<DLLNode<T>> node) const {
        if (!node || node == centinel) return false;
        if (node->visual.isMoving()) return true;
        return is_list_moving(node->next);
    }

    void perform_push_back(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " al final (TAIL)...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, sf::Color(155, 89, 182));
        newNode->visual.setOpacity(0);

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

        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " al final.");
    }

    void perform_push_front(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " al inicio (HEAD)...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, sf::Color(155, 89, 182));
        newNode->visual.setOpacity(0);

        auto first_node = centinel->next;
        newNode->next = first_node;
        newNode->prev = centinel;
        first_node->prev = newNode;
        centinel->next = newNode;

        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " al inicio.");
    }

    void perform_pop_front() {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        auto target = centinel->next;
        T val = target->data;
        this->enqueueStatus("Eliminando HEAD (" + std::to_string(val) + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, val]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado HEAD (" + std::to_string(val) + ").");
            return true;
        }, 0.42f));
    }

    void perform_pop_back() {
        if (centinel->prev == centinel) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        auto target = centinel->prev;
        T val = target->data;
        this->enqueueStatus("Eliminando TAIL (" + std::to_string(val) + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, val]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado TAIL (" + std::to_string(val) + ").");
            return true;
        }, 0.42f));
    }

    void perform_remove(T value) {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        this->enqueueStatus("Buscando " + std::to_string(value) + " para eliminar...");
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
                }, 0.42f));
                return;
            }
            current_node = current_node->next;
        }
        this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
    }

public:
    DoubleLinkedList(const sf::Font& f) : font(f) {
        centinel = std::make_shared<DLLNode<T>>(T(), font, sf::Color(155, 89, 182));
        centinel->visual.setOpacity(0);
        centinel->next = centinel;
        centinel->prev = centinel;
    }
    ~DoubleLinkedList() override { clear(); }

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
            this->enqueueStatus("Buscando " + std::to_string(value) + "...");
            auto current_node = centinel->next;
            int idx = 0;
            while (current_node != centinel) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(26, 188, 156), 0.26f));
                if (current_node->data == value) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + std::to_string(value) + " en posicion " + std::to_string(idx) + "!");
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
        this->setStatus("Lista Doble limpiada.");
    }

    void update_animations(std::shared_ptr<DLLNode<T>> node, float dt) {
        if (!node || node == centinel) return;
        node->visual.update(dt);
        update_animations(node->next, dt);
    }
    
    void update(float dt) override {
        update_animations(centinel->next, dt);
        if (!is_list_moving(centinel->next)) {
            this->processNextOperationIfIdle();
        }
    }
    
    void draw(sf::RenderWindow& window) override {
        update_positions(centinel->next, 440.f, 340.f);
        internal_draw(window, centinel->next);

        if (centinel->next != centinel) {
            auto headNode = centinel->next;
            auto tailNode = centinel->prev;
            if (headNode->visual.getOpacity() > 0) {
                DrawUtils::drawTag(window, headNode->visual.getPosition() + sf::Vector2f(0.f, -54.f), "HEAD", font, sf::Color(155, 89, 182), headNode->visual.getOpacity());
            }
            if (tailNode->visual.getOpacity() > 0) {
                float yOff = (tailNode == headNode) ? 54.f : -54.f;
                DrawUtils::drawTag(window, tailNode->visual.getPosition() + sf::Vector2f(0.f, yOff), "TAIL", font, sf::Color(192, 57, 143), tailNode->visual.getOpacity());
            }
        } else {
            DrawUtils::drawTag(window, {440.f, 340.f}, "NULL <- HEAD / TAIL -> NULL", font, sf::Color(70, 82, 104));
        }
    }
};
