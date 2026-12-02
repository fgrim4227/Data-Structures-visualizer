#pragma once
/**
 * @file BST.hpp
 * @brief Animated Binary Search Tree supporting successor and predecessor deletion.
 */
#include "Data_Structure.hpp"
#include "GenBinaryNode.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include <vector>
#include <unordered_map>
#include <queue>

/**
 * @brief Pointer-based Binary Search Tree with step-by-step SFML animations.
 *
 * Node positions are computed from an in-order traversal index so siblings and
 * subtrees never overlap horizontally, regardless of tree imbalance.
 *
 * @tparam T Comparable value type managed by DataStructure<T>.
 */
template <typename T>
class BST : public DataStructure<T> {
private:
    BinaryNode<T>* root = nullptr;
    const sf::Font& font;
    float hSpacing = 74.f;
    float vSpacing = 90.f;

    /**
     * @brief Walks down the tree, enqueues highlight commands, and fades in the new leaf.
     */
    void perform_insert(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Buscando posicion para insertar " + vStr + "...");
        BinaryNode<T>** currPtr = &root;
        while (*currPtr) {
            BinaryNode<T>* curr = *currPtr;
            if (this->isEqual(value, curr->data)) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + vStr + " ya existe en el BST.");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.28f));
            if (this->isLess(value, curr->data)) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        // Attach the node immediately so layout can target its position while it fades in.
        auto newNode = new BinaryNode<T>(value, font, sf::Color(46, 134, 222));
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));
        this->enqueueStatus("Insertado " + vStr + " en el BST.");
    }

    /**
     * @brief Recursively deletes @p key, replacing two-child nodes with their in-order successor.
     */
    BinaryNode<T>* remove_successor_immediate(BinaryNode<T>* node, const T& key) {
        if (!node) return nullptr;
        if (this->isLess(key, node->data)) node->left = remove_successor_immediate(node->left, key);
        else if (this->isGreater(key, node->data)) node->right = remove_successor_immediate(node->right, key);
        else {
            if (!node->left || !node->right) {
                BinaryNode<T>* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }
            // Minimum node in the right subtree is the in-order successor.
            BinaryNode<T>* temp = node->right;
            while (temp->left) temp = temp->left;
            node->data = temp->data;
            node->visual.setString(formatValue(node->data));
            node->right = remove_successor_immediate(node->right, temp->data);
        }
        return node;
    }

    /**
     * @brief Recursively deletes @p key, replacing two-child nodes with their in-order predecessor.
     */
    BinaryNode<T>* remove_predecessor_immediate(BinaryNode<T>* node, const T& key) {
        if (!node) return nullptr;
        if (this->isLess(key, node->data)) node->left = remove_predecessor_immediate(node->left, key);
        else if (this->isGreater(key, node->data)) node->right = remove_predecessor_immediate(node->right, key);
        else {
            if (!node->left || !node->right) {
                BinaryNode<T>* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }
            // Maximum node in the left subtree is the in-order predecessor.
            BinaryNode<T>* temp = node->left;
            while (temp->right) temp = temp->right;
            node->data = temp->data;
            node->visual.setString(formatValue(node->data));
            node->left = remove_predecessor_immediate(node->left, temp->data);
        }
        return node;
    }

    /**
     * @brief Enqueues highlights along the search path to @p key and its replacement node (if two children).
     * @return True if @p key exists in the tree.
     */
    bool highlight_search_for_delete(BinaryNode<T>* node, const T& key, bool useSuccessor) {
        BinaryNode<T>* curr = node;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(243, 156, 18), 0.28f));
            if (this->isLess(key, curr->data)) curr = curr->left;
            else if (this->isGreater(key, curr->data)) curr = curr->right;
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
     * @brief Computes target screen coordinates using in-order column index and tree depth.
     */
    void update_positions() {
        if (!root) return;
        std::unordered_map<BinaryNode<T>*, std::pair<int, int>> coords;
        int counter = 0;
        assign_inorder_indices(root, 0, counter, coords);

        // Anchor the root at centerX; every other node is placed at (inOrderIdx - rootIdx) * hSpacing.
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
     * @brief Draws edges first and nodes afterwards so circles render cleanly on top of lines.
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
     * @brief Returns true if any node in the subtree is still interpolating toward its target position.
     */
    bool is_tree_moving(BinaryNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_tree_moving(node->left) || is_tree_moving(node->right);
    }

    /**
     * @brief Advances per-node position and opacity animations across the subtree.
     */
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

    /**
     * @brief Constructs an empty BST using @p f for node labels.
     */
    BST(const sf::Font& f) : font(f) {}

    /**
     * @brief Releases all nodes and queued commands.
     */
    ~BST() override { clear(); }

    /**
     * @brief Enqueues an animated insertion of @p value.
     */
    void insert(T value) override {
        this->enqueueOperation([this, value]() {
            perform_insert(value);
        });
    }

    /**
     * @brief Inserts @p value synchronously without animation (used for file/preset loading).
     */
    void insertImmediate(T value) override {
        BinaryNode<T>** currPtr = &root;
        while (*currPtr) {
            if (this->isEqual(value, (*currPtr)->data)) return;
            currPtr = this->isLess(value, (*currPtr)->data) ? &((*currPtr)->left) : &((*currPtr)->right);
        }
        *currPtr = new BinaryNode<T>(value, font, sf::Color(46, 134, 222));
    }

    /**
     * @brief Exports stored values in level-order (BFS) so reloading reconstructs the same topology.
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
     * @brief Enqueues an animated removal using the default in-order successor strategy.
     */
    void remove(T value) override { remove_successor(value); }

    /**
     * @brief Enqueues an animated removal that replaces two-child nodes with their in-order successor.
     */
    void remove_successor(T value) {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + " para borrar (Sucesor)...");
            bool found = highlight_search_for_delete(root, value, true);
            if (!found) {
                this->enqueueStatus("Valor " + vStr + " no encontrado.");
                return;
            }
            // Delay structural mutation until the search highlights finish playing.
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value, vStr]() -> bool {
                root = remove_successor_immediate(root, value);
                this->setStatus("Eliminado " + vStr + " (Sucesor).");
                return true;
            }, 0.45f));
        });
    }

    /**
     * @brief Enqueues an animated removal that replaces two-child nodes with their in-order predecessor.
     */
    void remove_predecessor(T value) {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + " para borrar (Predecesor)...");
            bool found = highlight_search_for_delete(root, value, false);
            if (!found) {
                this->enqueueStatus("Valor " + vStr + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value, vStr]() -> bool {
                root = remove_predecessor_immediate(root, value);
                this->setStatus("Eliminado " + vStr + " (Predecesor).");
                return true;
            }, 0.45f));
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
        this->setStatus("BST limpiado.");
    }

    /**
     * @brief Advances node animations and starts the next queued operation once the tree settles.
     */
    void update(float dt) override {
        update_animations(root, dt);
        // Gate operation queue until all nodes finish gliding to their target coordinates.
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
            DrawUtils::drawTag(window, root->visual.getPosition() + sf::Vector2f(0.f, -52.f), "ROOT", font, sf::Color(46, 134, 222), root->visual.getOpacity());
        }
    }
};
