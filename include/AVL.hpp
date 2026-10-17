#pragma once
#include "Data_Structure.hpp"
#include "GenBinaryNode.hpp"
#include <algorithm>
#include <vector>

template <typename T>
class AVL : public DataStructure<T> {
private:
    BinaryNode<T>* root = nullptr;
    const sf::Font& font;

    int get_height(BinaryNode<T>* node) { return node ? node->height : 0; }
    int get_balance(BinaryNode<T>* node) { return node ? get_height(node->right) - get_height(node->left) : 0; }
    void update_height(BinaryNode<T>* node) { if (node) node->height = 1 + std::max(get_height(node->left), get_height(node->right)); }

    void rotate_left(BinaryNode<T>*& node) {
        BinaryNode<T>* R = node->right;
        node->right = R->left;
        R->left = node;
        update_height(node);
        update_height(R);
        node = R;
    }

    void rotate_right(BinaryNode<T>*& node) {
        BinaryNode<T>* L = node->left;
        node->left = L->right;
        L->right = node;
        update_height(node);
        update_height(L);
        node = L;
    }

    void enqueue_rebalance_steps(const std::vector<BinaryNode<T>**>& path) {
        for (auto it = path.rbegin(); it != path.rend(); ++it) {
            BinaryNode<T>** slot = *it;
            // Paso 1: Rotación interna si es caso Izquierda-Derecha (LR) o Derecha-Izquierda (RL)
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, slot]() -> bool {
                BinaryNode<T>* n = *slot;
                if (!n) return false;
                update_height(n);
                int balance = get_balance(n);
                if (balance < -1 && get_balance(n->left) > 0) {
                    rotate_left(n->left);
                    return true;
                }
                if (balance > 1 && get_balance(n->right) < 0) {
                    rotate_right(n->right);
                    return true;
                }
                return false;
            }, 0.5f));

            // Paso 2: Rotación principal en el subárbol actual
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, slot]() -> bool {
                BinaryNode<T>*& n = *slot;
                if (!n) return false;
                update_height(n);
                int balance = get_balance(n);
                if (balance < -1) {
                    rotate_right(n);
                    return true;
                }
                if (balance > 1) {
                    rotate_left(n);
                    return true;
                }
                return false;
            }, 0.5f));
        }
    }

    void perform_insert(T key) {
        std::vector<BinaryNode<T>**> path;
        BinaryNode<T>** currPtr = &root;

        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            if (key == curr->data) return;
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color::Red, 0.3f));
            path.push_back(currPtr);
            if (key < curr->data) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        // Color morado original del AVL: sf::Color(120, 40, 200)
        auto newNode = new BinaryNode<T>(key, font, sf::Color(120, 40, 200));
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.4f));

        // Encolamos las rotaciones de balanceo paso a paso DESPUÉS de que el nodo aparece
        enqueue_rebalance_steps(path);
    }

    void balance_sub_tree_immediate(BinaryNode<T>*& node) {
        if (!node) return;
        update_height(node);
        int balance = get_balance(node);
        if (balance < -1) {
            if (get_balance(node->left) > 0) rotate_left(node->left);
            rotate_right(node);
        } else if (balance > 1) {
            if (get_balance(node->right) < 0) rotate_right(node->right);
            rotate_left(node);
        }
    }

    void internal_delete_no_balance(BinaryNode<T>*& node, T key) {
        if (!node) return;
        if (key < node->data) internal_delete_no_balance(node->left, key);
        else if (key > node->data) internal_delete_no_balance(node->right, key);
        else {
            if (!node->left || !node->right) {
                BinaryNode<T>* temp = node->left ? node->left : node->right;
                delete node;
                node = temp;
            } else {
                BinaryNode<T>* temp = node->right;
                while (temp->left) temp = temp->left;
                node->data = temp->data;
                node->visual.setString(std::to_string(node->data));
                internal_delete_no_balance(node->right, temp->data);
            }
        }
    }

    void collect_rebalance_path_for_key(BinaryNode<T>** currPtr, T key, std::vector<BinaryNode<T>**>& path) {
        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            path.push_back(currPtr);
            if (key < curr->data) currPtr = &curr->left;
            else if (key > curr->data) currPtr = &curr->right;
            else {
                if (curr->left && curr->right) {
                    T succVal = curr->right->data;
                    BinaryNode<T>* temp = curr->right;
                    while (temp->left) {
                        temp = temp->left;
                        succVal = temp->data;
                    }
                    currPtr = &curr->right;
                    while (*currPtr && (*currPtr)->data != succVal) {
                        path.push_back(currPtr);
                        currPtr = &((*currPtr)->left);
                    }
                }
                break;
            }
        }
    }

    void perform_delete(T key) {
        BinaryNode<T>* curr = root;
        bool found = false;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(255, 165, 0), 0.3f));
            if (key < curr->data) curr = curr->left;
            else if (key > curr->data) curr = curr->right;
            else {
                found = true;
                if (curr->left && curr->right) {
                    BinaryNode<T>* succ = curr->right;
                    while (succ) {
                        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&succ->visual, sf::Color::Yellow, 0.25f));
                        succ = succ->left;
                    }
                }
                break;
            }
        }
        if (!found) return;

        std::vector<BinaryNode<T>**> path;
        collect_rebalance_path_for_key(&root, key, path);

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, key]() -> bool {
            internal_delete_no_balance(root, key);
            return true;
        }, 0.45f));

        enqueue_rebalance_steps(path);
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

    BinaryNode<T>* search_node(BinaryNode<T>* node, T key) {
        if (!node) return nullptr;
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color::Cyan, 0.3f));
        if (key < node->data) return search_node(node->left, key);
        if (key > node->data) return search_node(node->right, key);
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color::Green, 0.4f));
        return node;
    }

public:
    auto get_root() const { return root; }
    AVL(const sf::Font& f) : font(f) {}
    ~AVL() override { clear(); }

    void insert(T value) override {
        this->enqueueOperation([this, value]() {
            perform_insert(value);
        });
    }

    void remove(T value) override {
        this->enqueueOperation([this, value]() {
            perform_delete(value);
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
