#pragma once
#include "Data_Structure.hpp"
#include "GenBinaryNode.hpp"
#include "DrawUtils.hpp"
#include <algorithm>
#include <vector>
#include <unordered_map>

template <typename T>
class AVL : public DataStructure<T> {
private:
    BinaryNode<T>* root = nullptr;
    const sf::Font& font;
    float hSpacing = 76.f;
    float vSpacing = 95.f;

    int get_height(BinaryNode<T>* node) const { return node ? node->height : 0; }
    int get_balance(BinaryNode<T>* node) const { return node ? get_height(node->right) - get_height(node->left) : 0; }

    void refresh_node_label(BinaryNode<T>* node) {
        if (!node) return;
        int bf = get_balance(node);
        node->visual.setSubString("h:" + std::to_string(node->height) + " bf:" + std::to_string(bf));
    }

    void refresh_all_labels(BinaryNode<T>* node) {
        if (!node) return;
        refresh_all_labels(node->left);
        refresh_all_labels(node->right);
        node->height = 1 + std::max(get_height(node->left), get_height(node->right));
        refresh_node_label(node);
    }

    void update_height(BinaryNode<T>* node) {
        if (node) {
            node->height = 1 + std::max(get_height(node->left), get_height(node->right));
            refresh_node_label(node);
        }
    }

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
                    this->setStatus("Rotacion Doble (LR): Giro Izquierdo en " + std::to_string(n->left->data));
                    rotate_left(n->left);
                    refresh_all_labels(root);
                    return true;
                }
                if (balance > 1 && get_balance(n->right) < 0) {
                    this->setStatus("Rotacion Doble (RL): Giro Derecho en " + std::to_string(n->right->data));
                    rotate_right(n->right);
                    refresh_all_labels(root);
                    return true;
                }
                return false;
            }, 0.5f));

            // Paso 2: Rotación principal (LL o RR)
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, slot]() -> bool {
                BinaryNode<T>*& n = *slot;
                if (!n) return false;
                update_height(n);
                int balance = get_balance(n);
                if (balance < -1) {
                    this->setStatus("Rotacion Derecha en " + std::to_string(n->data));
                    rotate_right(n);
                    refresh_all_labels(root);
                    return true;
                }
                if (balance > 1) {
                    this->setStatus("Rotacion Izquierda en " + std::to_string(n->data));
                    rotate_left(n);
                    refresh_all_labels(root);
                    return true;
                }
                refresh_node_label(n);
                return false;
            }, 0.5f));
        }
    }

    void perform_insert(T key) {
        this->enqueueStatus("Insertando " + std::to_string(key) + " en AVL...");
        std::vector<BinaryNode<T>**> path;
        BinaryNode<T>** currPtr = &root;

        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            if (key == curr->data) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + std::to_string(key) + " ya existe.");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.28f));
            path.push_back(currPtr);
            if (key < curr->data) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        // Color morado distintivo del AVL
        auto newNode = new BinaryNode<T>(key, font, sf::Color(142, 68, 173));
        newNode->visual.setSubString("h:1 bf:0");
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));

        enqueue_rebalance_steps(path);
        this->enqueueCommand(std::make_unique<ActionCommand>([this, key]() {
            refresh_all_labels(root);
            this->setStatus("Insertado " + std::to_string(key) + " (AVL balanceado).");
        }));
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
        this->enqueueStatus("Buscando " + std::to_string(key) + " para borrar...");
        BinaryNode<T>* curr = root;
        bool found = false;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(243, 156, 18), 0.28f));
            if (key < curr->data) curr = curr->left;
            else if (key > curr->data) curr = curr->right;
            else {
                found = true;
                if (curr->left && curr->right) {
                    BinaryNode<T>* succ = curr->right;
                    while (succ) {
                        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&succ->visual, sf::Color(241, 196, 15), 0.25f));
                        succ = succ->left;
                    }
                }
                break;
            }
        }
        if (!found) {
            this->enqueueStatus("Valor " + std::to_string(key) + " no encontrado.");
            return;
        }

        std::vector<BinaryNode<T>**> path;
        collect_rebalance_path_for_key(&root, key, path);

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, key]() -> bool {
            internal_delete_no_balance(root, key);
            refresh_all_labels(root);
            return true;
        }, 0.45f));

        enqueue_rebalance_steps(path);
        this->enqueueCommand(std::make_unique<ActionCommand>([this, key]() {
            refresh_all_labels(root);
            this->setStatus("Eliminado " + std::to_string(key) + " (AVL balanceado).");
        }));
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

public:
    auto get_root() const { return root; }
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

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
            this->enqueueStatus("Buscando " + std::to_string(value) + "...");
            search_node(root, value);
        });
    }

    void clear() override {
        this->clearQueues();
        delete_tree(root);
        root = nullptr;
        this->setStatus("AVL limpiado.");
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
            DrawUtils::drawTag(window, root->visual.getPosition() + sf::Vector2f(0.f, -52.f), "ROOT", font, sf::Color(142, 68, 173), root->visual.getOpacity());
        }
    }
};
