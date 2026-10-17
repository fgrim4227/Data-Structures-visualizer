#pragma once
#include "Data_Structure.hpp"
#include "GenBinaryNode.hpp"
#include <vector>

template <typename T>
class BST : public DataStructure<T> {
private:
    BinaryNode<T>* root = nullptr;
    const sf::Font& font;

    void perform_insert(T value) {
        BinaryNode<T>** currPtr = &root;
        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            if (value == curr->data) return;
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color::Red, 0.3f));
            if (value < curr->data) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        auto newNode = new BinaryNode<T>(value, font, sf::Color::Blue);
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.4f));
    }

    BinaryNode<T>* remove_successor_immediate(BinaryNode<T>* node, T key) {
        if (!node) return nullptr;
        if (key < node->data) node->left = remove_successor_immediate(node->left, key);
        else if (key > node->data) node->right = remove_successor_immediate(node->right, key);
        else {
            if (!node->left || !node->right) {
                BinaryNode<T>* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }
            BinaryNode<T>* temp = node->right;
            while (temp->left) temp = temp->left;
            node->data = temp->data;
            node->visual.setString(std::to_string(node->data));
            node->right = remove_successor_immediate(node->right, temp->data);
        }
        return node;
    }

    BinaryNode<T>* remove_predecessor_immediate(BinaryNode<T>* node, T key) {
        if (!node) return nullptr;
        if (key < node->data) node->left = remove_predecessor_immediate(node->left, key);
        else if (key > node->data) node->right = remove_predecessor_immediate(node->right, key);
        else {
            if (!node->left || !node->right) {
                BinaryNode<T>* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }
            BinaryNode<T>* temp = node->left;
            while (temp->right) temp = temp->right;
            node->data = temp->data;
            node->visual.setString(std::to_string(node->data));
            node->left = remove_predecessor_immediate(node->left, temp->data);
        }
        return node;
    }

    void highlight_search_for_delete(BinaryNode<T>* node, T key, bool useSuccessor) {
        BinaryNode<T>* curr = node;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(255, 165, 0), 0.3f));
            if (key < curr->data) curr = curr->left;
            else if (key > curr->data) curr = curr->right;
            else {
                if (curr->left && curr->right) {
                    BinaryNode<T>* rep = useSuccessor ? curr->right : curr->left;
                    while (rep) {
                        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&rep->visual, sf::Color::Yellow, 0.25f));
                        rep = useSuccessor ? rep->left : rep->right;
                    }
                }
                break;
            }
        }
    }

    BinaryNode<T>* search_node(BinaryNode<T>* node, T key) {
        if (!node) return nullptr;
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color::Cyan, 0.3f));
        if (key < node->data) return search_node(node->left, key);
        if (key > node->data) return search_node(node->right, key);
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color::Green, 0.4f));
        return node;
    }

    void delete_tree(BinaryNode<T>* node) {
        if (!node) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

    void update_positions(BinaryNode<T>* node, float x, float y, float hOffset) {
        if (!node) return;
        node->visual.setTargetPosition(sf::Vector2f(x, y));
        update_positions(node->left, x - hOffset, y + 85.f, hOffset / 2.0f);
        update_positions(node->right, x + hOffset, y + 85.f, hOffset / 2.0f);
    }

    void internal_draw(sf::RenderWindow& window, BinaryNode<T>* node) {
        if (!node) return;
        if (node->left && node->left->visual.getOpacity() > 0) {
            sf::Color cLeft = sf::Color::White; cLeft.a = node->left->visual.getOpacity();
            sf::Color cRootL = sf::Color::Black; cRootL.a = cLeft.a;
            sf::Vertex line[] = { sf::Vertex(node->visual.getPosition(), cRootL), sf::Vertex(node->left->visual.getPosition(), cLeft) };
            window.draw(line, 2, sf::PrimitiveType::Lines);
        }
        if (node->right && node->right->visual.getOpacity() > 0) {
            sf::Color cRight = sf::Color::White; cRight.a = node->right->visual.getOpacity();
            sf::Color cRootR = sf::Color::Black; cRootR.a = cRight.a;
            sf::Vertex line[] = { sf::Vertex(node->visual.getPosition(), cRootR), sf::Vertex(node->right->visual.getPosition(), cRight) };
            window.draw(line, 2, sf::PrimitiveType::Lines);
        }
        internal_draw(window, node->left);
        internal_draw(window, node->right);
        if (node->visual.getOpacity() > 0) {
            window.draw(node->visual);
        }
    }

    bool is_tree_moving(BinaryNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_tree_moving(node->left) || is_tree_moving(node->right);
    }

    void update_animations(BinaryNode<T>* node, float dt) {
        if (!node) return;
        node->visual.update(dt);
        update_animations(node->left, dt);
        update_animations(node->right, dt);
    }

public:
    auto get_root() const { return root; }
    BST(const sf::Font& f) : font(f) {}
    ~BST() override { clear(); }

    void insert(T value) override {
        this->enqueueOperation([this, value]() {
            perform_insert(value);
        });
    }

    void remove(T value) override { remove_successor(value); }

    void remove_successor(T value) {
        this->enqueueOperation([this, value]() {
            highlight_search_for_delete(root, value, true);
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = remove_successor_immediate(root, value);
                return true;
            }, 0.45f));
        });
    }

    void remove_predecessor(T value) {
        this->enqueueOperation([this, value]() {
            highlight_search_for_delete(root, value, false);
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = remove_predecessor_immediate(root, value);
                return true;
            }, 0.45f));
        });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() {
            search_node(root, value);
        });
    }

    void clear() override {
        this->clearQueues();
        delete_tree(root);
        root = nullptr;
    }

    void update(float dt) override {
        update_animations(root, dt);
        if (!is_tree_moving(root)) {
            this->processNextOperationIfIdle();
        }
    }

    void draw(sf::RenderWindow& window) override {
        update_positions(root, 450.f, 60.f, 220.f);
        internal_draw(window, root);
    }
};
