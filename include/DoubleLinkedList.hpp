/**
 * @file DoubleLinkedList.hpp
 * @brief Visualized doubly linked list using an invisible sentinel node and shared_ptr links.
 *
 * Implements the DataStructure<T> interface with an internal circular sentinel
 * node (@c centinel) hidden at opacity 0 so head/tail insertions and deletions
 * require no null-pointer edge cases. Nodes are rendered linearly with
 * bidirectional arrows, HEAD/TAIL tags, and NULL ground symbols at both ends.
 */
#pragma once
#include "Data_Structure.hpp"
#include "VisualNode.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <memory>

/**
 * @brief Node shared by DoubleLinkedList and CircularDoubleLinkedList.
 * @tparam T Element value type stored in the node.
 */
template <typename T>
struct DLLNode {
    T data;
    std::shared_ptr<DLLNode<T>> next = nullptr;
    std::shared_ptr<DLLNode<T>> prev = nullptr;
    VisualNode visual;

    DLLNode(T val, const sf::Font& font, sf::Color col = sf::Color(155, 89, 182)) 
        : data(val), visual(formatValue(val), font, 34.f, col) {}
};

/**
 * @brief Animated doubly linked list with O(1) push/pop at both ends via a hidden sentinel.
 * @tparam T Element value type stored in the list.
 */
template <typename T>
class DoubleLinkedList : public DataStructure<T> {
private:
    std::shared_ptr<DLLNode<T>> centinel;
    const sf::Font& font;

    /** @brief Recursively assigns horizontal target coordinates until wrapping back to the sentinel. */
    void update_positions(std::shared_ptr<DLLNode<T>> node, float x, float y) {
        if (!node || node == centinel) return;
        node->visual.setTargetPosition(sf::Vector2f(x, y));
        update_positions(node->next, x + 145.f, y);
    }

    /** @brief Recursively draws NULL ground symbols at both ends, bidirectional arrows, and nodes. */
    void internal_draw(sf::RenderWindow& window, std::shared_ptr<DLLNode<T>> node) {
        if (!node || node == centinel) return;

        // Draw a left-pointing NULL ground symbol for HEAD (its prev is the hidden sentinel).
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
            // Draw a right-pointing NULL ground symbol for TAIL (its next is the hidden sentinel).
            sf::Vector2f p = node->visual.getPosition();
            DrawUtils::drawGroundSymbol(window, p, p + sf::Vector2f(85.f, 0.f), font, node->visual.getOpacity(), 34.f);
        }

        internal_draw(window, node->next);
        if (node->visual.getOpacity() > 0) {
            window.draw(node->visual);
        }
    }

    /** @brief Returns true if any data node is still interpolating toward its target position. */
    bool is_list_moving(std::shared_ptr<DLLNode<T>> node) const {
        if (!node || node == centinel) return false;
        if (node->visual.isMoving()) return true;
        return is_list_moving(node->next);
    }

    /** @brief Highlights existing nodes, links a new node before the sentinel, and fades it in. */
    void perform_push_back(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " al final (TAIL)...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, this->nodeColor);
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
        this->enqueueStatus("Insertado " + vStr + " al final.");
    }

    /** @brief Links a new node immediately after the sentinel and queues its fade-in animation. */
    void perform_push_front(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " al inicio (HEAD)...");
        auto newNode = std::make_shared<DLLNode<T>>(value, font, this->nodeColor);
        newNode->visual.setOpacity(0);

        auto first_node = centinel->next;
        newNode->next = first_node;
        newNode->prev = centinel;
        first_node->prev = newNode;
        centinel->next = newNode;

        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + vStr + " al inicio.");
    }

    /** @brief Highlights, fades out, and unlinks the HEAD node (centinel->next). */
    void perform_pop_front() {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        auto target = centinel->next;
        std::string vStr = formatValue(target->data);
        this->enqueueStatus("Eliminando HEAD (" + vStr + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, vStr]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado HEAD (" + vStr + ").");
            return true;
        }, 0.42f));
    }

    /** @brief Highlights, fades out, and unlinks the TAIL node (centinel->prev). */
    void perform_pop_back() {
        if (centinel->prev == centinel) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        auto target = centinel->prev;
        std::string vStr = formatValue(target->data);
        this->enqueueStatus("Eliminando TAIL (" + vStr + ")...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&target->visual, sf::Color(243, 156, 18), 0.3f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(&target->visual, 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, target, vStr]() -> bool {
            target->prev->next = target->next;
            target->next->prev = target->prev;
            this->setStatus("Eliminado TAIL (" + vStr + ").");
            return true;
        }, 0.42f));
    }

    /** @brief Linearly searches for the first node matching @p value and unlinks it if found. */
    void perform_remove(T value) {
        if (centinel->next == centinel) {
            this->enqueueStatus("La lista esta vacia.");
            return;
        }
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando " + vStr + " para eliminar...");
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
                }, 0.42f));
                return;
            }
            current_node = current_node->next;
        }
        this->enqueueStatus("Valor " + vStr + " no encontrado.");
    }

protected:
    void applyNodeColor(sf::Color c) override {
        auto curr = centinel->next;
        while (curr && curr != centinel) {
            curr->visual.setBaseColor(c);
            curr = curr->next;
        }
    }

public:
    /** @brief Initializes an empty list with a hidden self-referencing sentinel node. */
    DoubleLinkedList(const sf::Font& f) : font(f) {
        this->nodeColor = sf::Color(155, 89, 182);
        centinel = std::make_shared<DLLNode<T>>(T(), font, this->nodeColor);
        centinel->visual.setOpacity(0);
        centinel->next = centinel;
        centinel->prev = centinel;
    }

    void syncLayoutImmediate() override {
        update_positions(centinel->next, 460.f, 340.f);
        update_animations(centinel->next, 10.f);
    }

    ~DoubleLinkedList() override { clear(); }

    /** @brief Maps generic DataStructure::insert to push_back. */
    void insert(T value) override { push_back(value); }

    /** @brief Immediately appends a node without animation (used for bulk loading/type conversion). */
    void insertImmediate(T value) override {
        auto newNode = std::make_shared<DLLNode<T>>(value, font, this->nodeColor);
        auto last_node = centinel->prev;
        last_node->next = newNode;
        newNode->prev = last_node;
        newNode->next = centinel;
        centinel->prev = newNode;
    }

    /** @brief Exports all data node values from HEAD to TAIL as formatted strings. */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        auto curr = centinel->next;
        while (curr && curr != centinel) { out.push_back(formatValue(curr->data)); curr = curr->next; }
        return out;
    }

    /** @brief Enqueues an append operation at TAIL. */
    void push_back(T value) { this->enqueueOperation([this, value]() { perform_push_back(value); }); }

    /** @brief Enqueues a prepend operation at HEAD. */
    void push_front(T value) { this->enqueueOperation([this, value]() { perform_push_front(value); }); }

    /** @brief Enqueues removal of HEAD. */
    void pop_front() { this->enqueueOperation([this]() { perform_pop_front(); }); }

    /** @brief Enqueues removal of TAIL. */
    void pop_back() { this->enqueueOperation([this]() { perform_pop_back(); }); }

    /** @brief Enqueues removal of the first node matching @p value. */
    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove(value); });
    }

    /** @brief Enqueues a linear search from HEAD to TAIL for @p value. */
    void search(T value) override {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + "...");
            auto current_node = centinel->next;
            int idx = 0;
            while (current_node != centinel) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(26, 188, 156), 0.26f));
                if (current_node->data == value) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&current_node->visual, sf::Color(46, 204, 113), 0.55f));
                    this->enqueueStatus("Encontrado " + vStr + " en posicion " + std::to_string(idx) + "!");
                    return;
                }
                current_node = current_node->next;
                idx++;
            }
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
        });
    }

    /** @brief Breaks all shared_ptr next/prev cycles to prevent memory leaks and resets the sentinel. */
    void clear() override {
        this->clearQueues();
        if (centinel) {
            // Explicitly null out next/prev on every node to break shared_ptr reference cycles.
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
        this->setStatus("Lista Doble limpiada.");
    }

    /** @brief Recursively updates VisualNode animations for all data nodes. */
    void update_animations(std::shared_ptr<DLLNode<T>> node, float dt) {
        if (!node || node == centinel) return;
        node->visual.update(dt);
        update_animations(node->next, dt);
    }
    
    /** @brief Advances animations and triggers the next queued operation once all nodes settle. */
    void update(float dt) override {
        update_animations(centinel->next, dt);
        // Gate the next queued operation until all nodes finish moving.
        if (!is_list_moving(centinel->next)) {
            this->processNextOperationIfIdle();
        }
    }
    
    /** @brief Lays out and renders the doubly linked list along with HEAD and TAIL tags. */
    void draw(sf::RenderWindow& window) override {
        update_positions(centinel->next, 460.f, 340.f);
        internal_draw(window, centinel->next);

        if (centinel->next != centinel) {
            auto headNode = centinel->next;
            auto tailNode = centinel->prev;
            if (headNode->visual.getOpacity() > 0) {
                DrawUtils::drawTag(window, headNode->visual.getPosition() + sf::Vector2f(0.f, -54.f), "HEAD", font, this->nodeColor, headNode->visual.getOpacity());
            }
            if (tailNode->visual.getOpacity() > 0) {
                // Place TAIL below the node when HEAD and TAIL are the same single node.
                float yOff = (tailNode == headNode) ? 54.f : -54.f;
                DrawUtils::drawTag(window, tailNode->visual.getPosition() + sf::Vector2f(0.f, yOff), "TAIL", font, sf::Color(192, 57, 143), tailNode->visual.getOpacity());
            }
        } else {
            DrawUtils::drawTag(window, {460.f, 340.f}, "NULL <- HEAD / TAIL -> NULL", font, sf::Color(70, 82, 104));
        }
    }
};
