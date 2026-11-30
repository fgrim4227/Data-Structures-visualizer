#pragma once
#include "Data_Structure.hpp"
#include "VisualNode.hpp"
#include "DrawUtils.hpp"

template <typename T>
struct SLLNode {
    T data;
    SLLNode* next = nullptr;
    VisualNode visual;

    SLLNode(T val, const sf::Font& font) 
        : data(val), visual(std::to_string(val), font, 34.f, sf::Color(52, 152, 219)) {}
};

template <typename T>
class SingleLinkedList : public DataStructure<T> {
private:
    SLLNode<T>* head = nullptr;
    const sf::Font& font;

    void update_positions(SLLNode<T>* node, float x, float y) {
        if (!node) return;
        node->visual.setTargetPosition(sf::Vector2f(x, y));
        update_positions(node->next, x + 135.f, y);
    }

    void internal_draw(sf::RenderWindow& window, SLLNode<T>* node) {
        if (!node) return;
        if (node->next) {
            if (node->next->visual.getOpacity() > 0 && node->visual.getOpacity() > 0) {
                std::uint8_t a = std::min(node->visual.getOpacity(), node->next->visual.getOpacity());
                DrawUtils::drawArrow(window, node->visual.getPosition(), node->next->visual.getPosition(),
                                     sf::Color(185, 210, 240, a), 34.f, 36.f, 10.f);
            }
        } else if (node->visual.getOpacity() > 0) {
            sf::Vector2f p = node->visual.getPosition();
            DrawUtils::drawGroundSymbol(window, p, p + sf::Vector2f(85.f, 0.f), font, node->visual.getOpacity(), 34.f);
        }

        internal_draw(window, node->next);
        if (node->visual.getOpacity() > 0) {
            window.draw(node->visual);
        }
    }

    void delete_list(SLLNode<T>* node) {
        if (!node) return;
        delete_list(node->next);
        delete node;
    }

    bool is_list_moving(SLLNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_list_moving(node->next);
    }

    void perform_push_back(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " al final...");
        auto newNode = new SLLNode<T>(value, font);
        newNode->visual.setOpacity(0);
        
        if (!head) {
            head = newNode;
            this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
            this->enqueueStatus("Insertado " + std::to_string(value) + " como HEAD.");
            return;
        }

        SLLNode<T>* current = head;
        while (current->next) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(231, 76, 60), 0.22f));
            current = current->next;
        }
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(231, 76, 60), 0.22f));
        
        current->next = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " al final de la lista.");
    }

    void perform_push_front(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " al inicio (HEAD)...");
        auto newNode = new SLLNode<T>(value, font);
        newNode->visual.setOpacity(0);
        newNode->next = head;
        head = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " como nuevo HEAD.");
    }

    void perform_pop_front() {
        if (!head) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        T val = head->data;
        this->enqueueStatus("Eliminando HEAD (" + std::to_string(val) + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&head->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&head->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, val]() -> bool {
            if (head) {
                SLLNode<T>* temp = head;
                head = head->next;
                delete temp;
                this->setStatus("Eliminado HEAD (" + std::to_string(val) + ").");
            }
            return true;
        }, 0.4f));
    }

    void perform_remove(T value) {
        if (!head) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        this->enqueueStatus("Buscando " + std::to_string(value) + " para eliminar...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&head->visual, sf::Color(243, 156, 18), 0.26f));
        if (head->data == value) {
            this->enqueueCommand(std::make_unique<FadeOutCommand>(&head->visual, 0.25f));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                SLLNode<T>* temp = head;
                head = head->next;
                delete temp;
                this->setStatus("Eliminado " + std::to_string(value) + ".");
                return true;
            }, 0.42f));
            return;
        }

        SLLNode<T>* current = head;
        while (current->next && current->next->data != value) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->next->visual, sf::Color(243, 156, 18), 0.26f));
            current = current->next;
        }

        if (current->next) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->next->visual, sf::Color(243, 156, 18), 0.26f));
            this->enqueueCommand(std::make_unique<FadeOutCommand>(&current->next->visual, 0.25f));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, current, value]() -> bool {
                SLLNode<T>* temp = current->next;
                current->next = current->next->next;
                delete temp;
                this->setStatus("Eliminado " + std::to_string(value) + ".");
                return true;
            }, 0.42f));
        } else {
            this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
        }
    }

public:
    SingleLinkedList(const sf::Font& f) : font(f) {}
    ~SingleLinkedList() override { clear(); }

    void insert(T value) override { push_back(value); }

    void push_back(T value) {
        this->enqueueOperation([this, value]() { perform_push_back(value); });
    }

    void push_front(T value) {
        this->enqueueOperation([this, value]() { perform_push_front(value); });
    }

    void pop_front() {
        this->enqueueOperation([this]() { perform_pop_front(); });
    }

    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove(value); });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + "...");
            SLLNode<T>* current = head;
            int idx = 0;
            while (current) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(26, 188, 156), 0.26f));
                if (current->data == value) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + std::to_string(value) + " en posicion " + std::to_string(idx) + "!");
                    return;
                }
                current = current->next;
                idx++;
            }
            this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
        });
    }

    void clear() override {
        this->clearQueues();
        delete_list(head);
        head = nullptr;
        this->setStatus("Lista Simple limpiada.");
    }

    void update_animations(SLLNode<T>* node, float dt) {
        if (!node) return;
        node->visual.update(dt);
        update_animations(node->next, dt);
    }
    
    void update(float dt) override {
        update_animations(head, dt);
        if (!is_list_moving(head)) {
            this->processNextOperationIfIdle();
        }
    }
    
    void draw(sf::RenderWindow& window) override {
        update_positions(head, 400.f, 340.f);
        internal_draw(window, head);
        if (head && head->visual.getOpacity() > 0) {
            DrawUtils::drawTag(window, head->visual.getPosition() + sf::Vector2f(0.f, -54.f), "HEAD", font, sf::Color(52, 152, 219), head->visual.getOpacity());
        } else {
            DrawUtils::drawTag(window, {400.f, 340.f}, "HEAD -> NULL", font, sf::Color(70, 82, 104));
        }
    }
};
