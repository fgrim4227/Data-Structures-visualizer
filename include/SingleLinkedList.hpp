/**
 * @file SingleLinkedList.hpp
 * @brief Visualized singly linked list with raw-pointer nodes, HEAD tag, and tail ground/NULL symbol.
 *
 * Implements the DataStructure<T> interface using manually managed SLLNode<T>
 * nodes linked via a single @c next pointer. Renders nodes left-to-right with
 * directional arrows and a ground symbol terminating the tail.
 */
#pragma once
#include "Data_Structure.hpp"
#include "VisualNode.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"

/**
 * @brief Node for a singly linked list holding data, a next pointer, and its visual representation.
 * @tparam T Element value type stored in the node.
 */
template <typename T>
struct SLLNode {
    T data;
    SLLNode* next = nullptr;
    VisualNode visual;

    SLLNode(T val, const sf::Font& font, sf::Color col = sf::Color(52, 152, 219)) 
        : data(val), visual(formatValue(val), font, 34.f, col) {}
};

/**
 * @brief Animated singly linked list supporting push_back, push_front, pop_front, remove, and search.
 * @tparam T Element value type stored in the list.
 */
template <typename T>
class SingleLinkedList : public DataStructure<T> {
private:
    SLLNode<T>* head = nullptr;
    const sf::Font& font;

    /** @brief Recursively assigns horizontal target coordinates to each node starting from @p node. */
    void update_positions(SLLNode<T>* node, float x, float y) {
        if (!node) return;
        node->visual.setTargetPosition(sf::Vector2f(x, y));
        update_positions(node->next, x + 135.f, y);
    }

    /** @brief Recursively draws link arrows (or a NULL ground symbol at the tail) and node circles. */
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

    /** @brief Recursively frees all nodes starting from @p node in post-order. */
    void delete_list(SLLNode<T>* node) {
        if (!node) return;
        delete_list(node->next);
        delete node;
    }

    /** @brief Returns true if any node in the list is currently animating its position. */
    bool is_list_moving(SLLNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_list_moving(node->next);
    }

    /** @brief Traverses from HEAD to tail, links a new node at the end, and queues its animation. */
    void perform_push_back(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " al final...");
        auto newNode = new SLLNode<T>(value, font, this->nodeColor);
        newNode->visual.setOpacity(0);
        
        if (!head) {
            head = newNode;
            this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
            this->enqueueStatus("Insertado " + vStr + " como HEAD.");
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
        this->enqueueStatus("Insertado " + vStr + " al final de la lista.");
    }

    /** @brief Inserts a new node in O(1) at HEAD and queues its fade-in animation. */
    void perform_push_front(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " al inicio (HEAD)...");
        auto newNode = new SLLNode<T>(value, font, this->nodeColor);
        newNode->visual.setOpacity(0);
        newNode->next = head;
        head = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + vStr + " como nuevo HEAD.");
    }

    /** @brief Highlights, fades out, and unlinks/deletes the current HEAD node. */
    void perform_pop_front() {
        if (!head) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        std::string vStr = formatValue(head->data);
        this->enqueueStatus("Eliminando HEAD (" + vStr + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&head->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&head->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, vStr]() -> bool {
            if (head) {
                SLLNode<T>* temp = head;
                head = head->next;
                delete temp;
                this->setStatus("Eliminado HEAD (" + vStr + ").");
            }
            return true;
        }, 0.4f));
    }

    /** @brief Traverses the list to find and delete the first node matching @p value. */
    void perform_remove(T value) {
        if (!head) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " para eliminar...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&head->visual, sf::Color(243, 156, 18), 0.26f));
        if (head->data == value) {
            this->enqueueCommand(std::make_unique<FadeOutCommand>(&head->visual, 0.25f));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, vStr]() -> bool {
                if (head) {
                    SLLNode<T>* temp = head;
                    head = head->next;
                    delete temp;
                    this->setStatus("Eliminado " + vStr + ".");
                }
                return true;
            }, 0.42f));
            return;
        }

        // Stop at the predecessor so we can relink current->next around the deleted node.
        SLLNode<T>* current = head;
        while (current->next && current->next->data != value) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->next->visual, sf::Color(243, 156, 18), 0.26f));
            current = current->next;
        }

        if (current->next) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->next->visual, sf::Color(243, 156, 18), 0.26f));
            this->enqueueCommand(std::make_unique<FadeOutCommand>(&current->next->visual, 0.25f));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, current, vStr]() -> bool {
                if (current && current->next) {
                    SLLNode<T>* temp = current->next;
                    current->next = current->next->next;
                    delete temp;
                    this->setStatus("Eliminado " + vStr + ".");
                }
                return true;
            }, 0.42f));
        } else {
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
        }
    }

protected:
    void applyNodeColor(sf::Color c) override {
        SLLNode<T>* curr = head;
        while (curr) {
            curr->visual.setBaseColor(c);
            curr = curr->next;
        }
    }

public:
    /** @brief Constructs an empty singly linked list bound to the given SFML font. */
    SingleLinkedList(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(52, 152, 219);
    }

    void syncLayoutImmediate() override {
        update_positions(head, 420.f, 340.f);
        update_animations(head, 10.f);
    }

    ~SingleLinkedList() override { clear(); }

    /** @brief Maps generic DataStructure::insert to push_back. */
    void insert(T value) override { push_back(value); }

    /** @brief Immediately appends a node without animation (used for bulk loading/type conversion). */
    void insertImmediate(T value) override {
        auto* newNode = new SLLNode<T>(value, font, this->nodeColor);
        if (!head) { head = newNode; return; }
        SLLNode<T>* curr = head;
        while (curr->next) curr = curr->next;
        curr->next = newNode;
    }

    /** @brief Exports all node values from HEAD to tail as formatted strings. */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        SLLNode<T>* curr = head;
        while (curr) { out.push_back(formatValue(curr->data)); curr = curr->next; }
        return out;
    }

    /** @brief Enqueues an append operation at the tail of the list. */
    void push_back(T value) { this->enqueueOperation([this, value]() { perform_push_back(value); }); }

    /** @brief Enqueues an O(1) insertion at HEAD. */
    void push_front(T value) { this->enqueueOperation([this, value]() { perform_push_front(value); }); }

    /** @brief Enqueues an O(1) removal of the HEAD node. */
    void pop_front() { this->enqueueOperation([this]() { perform_pop_front(); }); }

    /** @brief Enqueues removal of the first node matching @p value. */
    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove(value); });
    }

    /** @brief Enqueues a linear search from HEAD to tail for @p value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + "...");
            SLLNode<T>* current = head;
            int idx = 0;
            while (current) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(26, 188, 156), 0.26f));
                if (current->data == value) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current->visual, sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + vStr + " en posicion " + std::to_string(idx) + "!");
                    return;
                }
                current = current->next;
                idx++;
            }
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
        });
    }

    /** @brief Deletes all nodes, resets HEAD to nullptr, and clears pending animations. */
    void clear() override {
        this->clearQueues();
        delete_list(head);
        head = nullptr;
        this->setStatus("Lista Simple limpiada.");
    }

    /** @brief Recursively advances VisualNode animations for every node in the list. */
    void update_animations(SLLNode<T>* node, float dt) {
        if (!node) return;
        node->visual.update(dt);
        update_animations(node->next, dt);
    }
    
    /** @brief Updates node animations and dispatches the next queued operation when settled. */
    void update(float dt) override {
        update_animations(head, dt);
        // Gate the next queued operation until all nodes reach their target positions.
        if (!is_list_moving(head)) {
            this->processNextOperationIfIdle();
        }
    }
    
    /** @brief Positions and renders all nodes, link arrows, tail ground symbol, and HEAD tag. */
    void draw(sf::RenderWindow& window) override {
        update_positions(head, 420.f, 340.f);
        internal_draw(window, head);
        if (head && head->visual.getOpacity() > 0) {
            DrawUtils::drawTag(window, head->visual.getPosition() + sf::Vector2f(0.f, -54.f), "HEAD", font, this->nodeColor, head->visual.getOpacity());
        } else {
            DrawUtils::drawTag(window, {420.f, 340.f}, "HEAD -> NULL", font, sf::Color(70, 82, 104));
        }
    }
};
