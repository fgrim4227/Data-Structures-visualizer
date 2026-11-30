#pragma once
#include "Data_Structure.hpp"
#include "GenBinaryNode.hpp"
#include "DrawUtils.hpp"
#include <vector>
#include <unordered_map>

template <typename T>
class BST : public DataStructure<T> {
private:
    BinaryNode<T>* root = nullptr;
    const sf::Font& font;
    float hSpacing = 72.f;
    float vSpacing = 90.f;

    void perform_insert(T value) {
        this->enqueueStatus("Buscando posicion para insertar " + std::to_string(value) + "...");
        BinaryNode<T>** currPtr = &root;
        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            if (value == curr->data) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + std::to_string(value) + " ya existe en el BST.");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.28f));
            if (value < curr->data) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        auto newNode = new BinaryNode<T>(value, font, sf::Color(46, 134, 222));
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " en el BST.");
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

    bool highlight_search_for_delete(BinaryNode<T>* node, T key, bool useSuccessor) {
        BinaryNode<T>* curr = node;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(243, 156, 18), 0.28f));
            if (key < curr->data) curr = curr->left;
            else if (key > curr->data) curr = curr->right;
            else {
                if (curr->left && curr->right) {
                    BinaryNode<T>* rep = useSuccessor ? curr->right : curr->left;
                    while (rep) {
                        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&rep->visual, sf::Color(241, 196, 15), 0.25f));
                        rep = useSuccessor ? rep->left : rep->right;
                    }
                }
                return true;
            }
        }
        return false;
    }

    void search_node(BinaryNode<T>* node, T key) {
        if (!node) {
            this->enqueueStatus("Valor " + std::to_string(key) + " no encontrado.");
            return;
        }
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color(26, 188, 156), 0.28f));
        if (key < node->data) search_node(node->left, key);
        else if (key > node->data) search_node(node->right, key);
        else {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color(46, 204, 113), 0.55f));
            this->enqueueStatus("Encontrado " + std::to_string(key) + "!");
        }
    }

    void delete_tree(BinaryNode<T>* node) {
        if (!node) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

    void assign_inorder_indices(BinaryNode<T>* node, int depth, int& counter,
                                std::unordered_map<BinaryNode<T>*, std::pair<int, int>>& coords) {
        if (!node) return;
        assign_inorder_indices(node->left, depth + 1, counter, coords);
        coords[node] = {counter++, depth};
        assign_inorder_indices(node->right, depth + 1, counter, coords);
    }

    void update_positions() {
        if (!root) return;
        std::unordered_map<BinaryNode<T>*, std::pair<int, int>> coords;
        int counter = 0;
        assign_inorder_indices(root, 0, counter, coords);

        float rootIdx = static_cast<float>(coords[root].first);
        float centerX = 760.f;
        float startY = 100.f;

        for (auto& [node, pos] : coords) {
            float x = centerX + (static_cast<float>(pos.first) - rootIdx) * hSpacing;
            float y = startY + static_cast<float>(pos.second) * vSpacing;
            node->visual.setTargetPosition({x, y});
        }
    }

    void internal_draw(sf::RenderWindow& window, BinaryNode<T>* node) {
        if (!node) return;
        if (node->left && node->left->visual.getOpacity() > 0) {
            DrawUtils::drawTreeEdge(window, node->visual.getPosition(), node->left->visual.getPosition(), node->left->visual.getOpacity());
        }
        if (node->right && node->right->visual.getOpacity() > 0) {
            DrawUtils::drawTreeEdge(window, node->visual.getPosition(), node->right->visual.getPosition(), node->right->visual.getOpacity());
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
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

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
            this->enqueueStatus("Buscando " + std::to_string(value) + " para borrar (Sucesor)...");
            bool found = highlight_search_for_delete(root, value, true);
            if (!found) {
                this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = remove_successor_immediate(root, value);
                this->setStatus("Eliminado " + std::to_string(value) + " (Sucesor).");
                return true;
            }, 0.45f));
        });
    }

    void remove_predecessor(T value) {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + " para borrar (Predecesor)...");
            bool found = highlight_search_for_delete(root, value, false);
            if (!found) {
                this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = remove_predecessor_immediate(root, value);
                this->setStatus("Eliminado " + std::to_string(value) + " (Predecesor).");
                return true;
            }, 0.45f));
        });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + "...");
            search_node(root, value);
        });
    }

    void clear() override {
        this->clearQueues();
        delete_tree(root);
        root = nullptr;
        this->setStatus("BST limpiado.");
    }

    void update(float dt) override {
        update_animations(root, dt);
        if (!is_tree_moving(root)) {
            this->processNextOperationIfIdle();
        }
    }

    void draw(sf::RenderWindow& window) override {
        update_positions();
        internal_draw(window, root);
        if (root && root->visual.getOpacity() > 0) {
            DrawUtils::drawTag(window, root->visual.getPosition() + sf::Vector2f(0.f, -52.f), "ROOT", font, sf::Color(46, 134, 222), root->visual.getOpacity());
        }
    }
};
