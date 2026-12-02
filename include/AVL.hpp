#pragma once
/**
 * @file AVL.hpp
 * @brief Animated self-balancing AVL tree with step-by-step single rotations and h/bf sub-labels.
 */
#include "Data_Structure.hpp"
#include "GenBinaryNode.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <queue>

/**
 * @brief Self-balancing AVL Binary Search Tree with animated rotations.
 *
 * After an insertion or deletion mutates the tree, rebalancing runs one rotation
 * per animated command so double rotations (LR/RL) and cascading post-delete
 * rotations are each clearly visible.
 *
 * @tparam T Comparable value type managed by DataStructure<T>.
 */
template <typename T>
class AVL : public DataStructure<T> {
private:
    BinaryNode<T>* root = nullptr;
    const sf::Font& font;
    float hSpacing = 78.f;
    float vSpacing = 95.f;

    int get_height(BinaryNode<T>* node) const { return node ? node->height : 0; }
    // Balance factor convention: height(right) - height(left); < -1 is left-heavy, > 1 is right-heavy.
    int get_balance(BinaryNode<T>* node) const { return node ? get_height(node->right) - get_height(node->left) : 0; }

    /**
     * @brief Updates the node's visual sub-label with its current height and balance factor.
     */
    void refresh_node_label(BinaryNode<T>* node) {
        if (!node) return;
        int bf = get_balance(node);
        node->visual.setSubString("h:" + std::to_string(node->height) + " bf:" + std::to_string(bf));
    }

    /**
     * @brief Recomputes heights and h/bf sub-labels bottom-up across the entire subtree.
     */
    void refresh_all_labels(BinaryNode<T>* node) {
        if (!node) return;
        refresh_all_labels(node->left);
        refresh_all_labels(node->right);
        node->height = 1 + std::max(get_height(node->left), get_height(node->right));
        refresh_node_label(node);
    }

    /**
     * @brief Recomputes a single node's cached height from its children and updates its label.
     */
    void update_height(BinaryNode<T>* node) {
        if (node) {
            node->height = 1 + std::max(get_height(node->left), get_height(node->right));
            refresh_node_label(node);
        }
    }

    /**
     * @brief Performs a left rotation around @p node and updates heights of the two affected nodes.
     */
    void rotate_left(BinaryNode<T>*& node) {
        BinaryNode<T>* R = node->right;
        node->right = R->left;
        R->left = node;
        update_height(node);
        update_height(R);
        node = R;
    }

    /**
     * @brief Performs a right rotation around @p node and updates heights of the two affected nodes.
     */
    void rotate_right(BinaryNode<T>*& node) {
        BinaryNode<T>* L = node->left;
        node->left = L->right;
        L->right = node;
        update_height(node);
        update_height(L);
        node = L;
    }

    /**
     * @brief Finds the deepest unbalanced node in post-order and applies exactly one rotation.
     *
     * Searching dynamically from the root on each animation step avoids capturing
     * raw Node** pointers inside queued commands, preventing dangling pointers.
     * Double rotations (LR/RL) execute their inner child rotation here and let
     * the next enqueued step perform the outer rotation.
     *
     * @return True if a rotation was performed, false if the subtree is already balanced.
     */
    bool perform_single_rebalance_step(BinaryNode<T>*& node) {
        if (!node) return false;
        if (perform_single_rebalance_step(node->left)) return true;
        if (perform_single_rebalance_step(node->right)) return true;

        update_height(node);
        int balance = get_balance(node);
        if (balance < -1) {
            if (get_balance(node->left) > 0) {
                this->setStatus("Rotacion Doble (LR): Giro Izquierdo en " + formatValue(node->left->data));
                rotate_left(node->left);
            } else {
                this->setStatus("Rotacion Derecha (LL) en " + formatValue(node->data));
                rotate_right(node);
            }
            refresh_all_labels(root);
            return true;
        }
        if (balance > 1) {
            if (get_balance(node->right) < 0) {
                this->setStatus("Rotacion Doble (RL): Giro Derecho en " + formatValue(node->right->data));
                rotate_right(node->right);
            } else {
                this->setStatus("Rotacion Izquierda (RR) en " + formatValue(node->data));
                rotate_left(node);
            }
            refresh_all_labels(root);
            return true;
        }
        return false;
    }

    /**
     * @brief Enqueues a rebalance command that self-schedules another step whenever a rotation occurs.
     * @param finalMsg Status message displayed once the tree is fully balanced.
     */
    void enqueue_rebalance_loop(const std::string& finalMsg) {
        // Each step performs at most one rotation so nodes animate smoothly between rotations.
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, finalMsg]() -> bool {
            refresh_all_labels(root);
            if (perform_single_rebalance_step(root)) {
                enqueue_rebalance_loop(finalMsg);
                return true;
            }
            this->setStatus(finalMsg);
            return false;
        }, 0.5f));
    }

    /**
     * @brief Animates BST descent and leaf fade-in, then schedules incremental AVL rebalancing.
     */
    void perform_insert(T key) {
        std::string vStr = formatValue(key);
        this->enqueueStatus("Insertando " + vStr + " en AVL...");
        BinaryNode<T>** currPtr = &root;

        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            if (this->isEqual(key, curr->data)) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + vStr + " ya existe.");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.28f));
            currPtr = this->isLess(key, curr->data) ? &curr->left : &curr->right;
        }

        auto newNode = new BinaryNode<T>(key, font, sf::Color(142, 68, 173));
        newNode->visual.setSubString("h:1 bf:0");
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));

        enqueue_rebalance_loop("Insertado " + vStr + " (AVL balanceado).");
    }

    /**
     * @brief Standard BST deletion by in-order successor without immediate rebalancing.
     */
    void internal_delete_no_balance(BinaryNode<T>*& node, const T& key) {
        if (!node) return;
        if (this->isLess(key, node->data)) internal_delete_no_balance(node->left, key);
        else if (this->isGreater(key, node->data)) internal_delete_no_balance(node->right, key);
        else {
            if (!node->left || !node->right) {
                BinaryNode<T>* temp = node->left ? node->left : node->right;
                delete node;
                node = temp;
            } else {
                BinaryNode<T>* temp = node->right;
                while (temp->left) temp = temp->left;
                node->data = temp->data;
                node->visual.setString(formatValue(node->data));
                internal_delete_no_balance(node->right, temp->data);
            }
        }
    }

    /**
     * @brief Highlights the search path, deletes @p key, and schedules incremental AVL rebalancing.
     */
    void perform_delete(T key) {
        std::string vStr = formatValue(key);
        this->enqueueStatus("Buscando " + vStr + " para borrar...");
        BinaryNode<T>* curr = root;
        bool found = false;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(243, 156, 18), 0.28f));
            if (this->isLess(key, curr->data)) curr = curr->left;
            else if (this->isGreater(key, curr->data)) curr = curr->right;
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
            this->enqueueStatus("Valor " + vStr + " no encontrado.");
            return;
        }

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, key]() -> bool {
            internal_delete_no_balance(root, key);
            refresh_all_labels(root);
            return true;
        }, 0.45f));

        enqueue_rebalance_loop("Eliminado " + vStr + " (AVL balanceado).");
    }

    /**
     * @brief Post-order recursive deallocation of all nodes in a subtree.
     */
    void delete_tree(BinaryNode<T>* node) {
        if (!node) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

    /**
     * @brief Assigns each node its (in-order index, depth) pair for overlap-free layout.
     */
    void assign_inorder_indices(BinaryNode<T>* node, int depth, int& counter,
                                std::unordered_map<BinaryNode<T>*, std::pair<int, int>>& coords) {
        if (!node) return;
        assign_inorder_indices(node->left, depth + 1, counter, coords);
        coords[node] = {counter++, depth};
        assign_inorder_indices(node->right, depth + 1, counter, coords);
    }

    /**
     * @brief Maps (in-order index, depth) coordinates to screen positions centered on the root.
     */
    void update_positions() {
        if (!root) return;
        std::unordered_map<BinaryNode<T>*, std::pair<int, int>> coords;
        int counter = 0;
        assign_inorder_indices(root, 0, counter, coords);

        float rootIdx = static_cast<float>(coords[root].first);
        float centerX = 780.f;
        float startY = 100.f;

        for (auto& [node, pos] : coords) {
            float x = centerX + (static_cast<float>(pos.first) - rootIdx) * hSpacing;
            float y = startY + static_cast<float>(pos.second) * vSpacing;
            node->visual.setTargetPosition({x, y});
        }
    }

    /**
     * @brief Draws edges before nodes so node circles sit cleanly over connecting lines.
     */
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

    /**
     * @brief Returns true if any node is still interpolating to its target position.
     */
    bool is_tree_moving(BinaryNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_tree_moving(node->left) || is_tree_moving(node->right);
    }

    /**
     * @brief Advances visual interpolation and opacity animations for every node in the subtree.
     */
    void update_animations(BinaryNode<T>* node, float dt) {
        if (!node) return;
        node->visual.update(dt);
        update_animations(node->left, dt);
        update_animations(node->right, dt);
    }

    /**
     * @brief Recursively animates a binary search for @p key.
     */
    void search_node(BinaryNode<T>* node, const T& key) {
        if (!node) {
            this->enqueueStatus("Valor " + formatValue(key) + " no encontrado.");
            return;
        }
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color(26, 188, 156), 0.28f));
        if (this->isLess(key, node->data)) search_node(node->left, key);
        else if (this->isGreater(key, node->data)) search_node(node->right, key);
        else {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&node->visual, sf::Color(46, 204, 113), 0.55f));
            this->enqueueStatus("Encontrado " + formatValue(key) + "!");
        }
    }

    /**
     * @brief Synchronous recursive AVL insertion with immediate rebalancing on unwind.
     */
    void insert_immediate_rec(BinaryNode<T>*& node, const T& key) {
        if (!node) {
            node = new BinaryNode<T>(key, font, sf::Color(142, 68, 173));
            node->visual.setSubString("h:1 bf:0");
            return;
        }
        if (this->isEqual(key, node->data)) return;
        if (this->isLess(key, node->data)) insert_immediate_rec(node->left, key);
        else insert_immediate_rec(node->right, key);

        update_height(node);
        int bal = get_balance(node);
        if (bal < -1) {
            if (get_balance(node->left) > 0) rotate_left(node->left);
            rotate_right(node);
        } else if (bal > 1) {
            if (get_balance(node->right) < 0) rotate_right(node->right);
            rotate_left(node);
        }
    }

public:
    auto get_root() const { return root; }
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

    /**
     * @brief Constructs an empty AVL tree using @p f for node labels.
     */
    AVL(const sf::Font& f) : font(f) {}

    /**
     * @brief Releases all nodes and queued commands.
     */
    ~AVL() override { clear(); }

    /**
     * @brief Enqueues an animated insertion and rebalancing for @p value.
     */
    void insert(T value) override {
        this->enqueueOperation([this, value]() {
            perform_insert(value);
        });
    }

    /**
     * @brief Inserts @p value synchronously with immediate balancing (used for bulk loading).
     */
    void insertImmediate(T value) override {
        insert_immediate_rec(root, value);
        refresh_all_labels(root);
    }

    /**
     * @brief Exports stored values in level-order (BFS).
     */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        if (!root) return out;
        std::queue<BinaryNode<T>*> q;
        q.push(root);
        while (!q.empty()) {
            auto* n = q.front(); q.pop();
            out.push_back(formatValue(n->data));
            if (n->left) q.push(n->left);
            if (n->right) q.push(n->right);
        }
        return out;
    }

    /**
     * @brief Enqueues an animated deletion and rebalancing for @p value.
     */
    void remove(T value) override {
        this->enqueueOperation([this, value]() {
            perform_delete(value);
        });
    }

    /**
     * @brief Enqueues an animated search for @p value.
     */
    void search(T value) override {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + formatValue(value) + "...");
            search_node(root, value);
        });
    }

    /**
     * @brief Cancels pending animations and frees all nodes.
     */
    void clear() override {
        this->clearQueues();
        delete_tree(root);
        root = nullptr;
        this->setStatus("AVL limpiado.");
    }

    /**
     * @brief Advances node animations and starts the next queued operation once the tree settles.
     */
    void update(float dt) override {
        update_animations(root, dt);
        if (!is_tree_moving(root)) {
            this->processNextOperationIfIdle();
        }
    }

    /**
     * @brief Recomputes layout targets and renders the tree and ROOT badge.
     */
    void draw(sf::RenderWindow& window) override {
        update_positions();
        internal_draw(window, root);
        if (root && root->visual.getOpacity() > 0) {
            DrawUtils::drawTag(window, root->visual.getPosition() + sf::Vector2f(0.f, -52.f), "ROOT", font, sf::Color(142, 68, 173), root->visual.getOpacity());
        }
    }
};
