#pragma once
/**
 * @file Treap.hpp
 * @brief Animated Treap (randomized BST + max-heap) supporting standard and Split/Merge deletion.
 */
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include "ValueUtils.hpp"
#include "TreeLayout.hpp"
#include <cstdlib>
#include <random>
#include <vector>
#include <string>
#include <queue>
#include <sstream>

/**
 * @brief Node for a Treap storing both a BST key and a random max-heap priority.
 * @tparam T Comparable value type.
 */
template <typename T>
struct TreapNode {
    T data;
    int priority;
    TreapNode* left = nullptr;
    TreapNode* right = nullptr;
    VisualNode visual;

    /**
     * @brief Constructs a Treap node with an assigned priority in [0, 999] displayed as a sub-label.
     */
    TreapNode(T val, const sf::Font& font, int prio, sf::Color col = sf::Color(211, 84, 0)) 
        : data(val), 
          priority(prio), 
          visual(formatValue(val), font, 40.f, col) {
        visual.setSubString("P:" + std::to_string(priority));
    }
};

/**
 * @brief Randomized Binary Search Tree maintaining a max-heap invariant on node priorities.
 *
 * Insertion attaches the new key as a BST leaf and then restores the heap
 * invariant one animated rotation at a time. Deletion is available both via
 * direct child-subtree merge and via comparator-based Split/Merge.
 *
 * @tparam T Comparable value type managed by DataStructure<T>.
 */
template <typename T>
class Treap : public DataStructure<T> {
private:
    TreapNode<T>* root = nullptr;
    const sf::Font& font;
    std::mt19937 rng;
    float hSpacing = 86.f;
    float vSpacing = 100.f;

    int next_priority() {
        return static_cast<int>(rng() % 1000u);
    }

    /**
     * @brief Rotates @p node left to promote its right child.
     */
    void rotate_left(TreapNode<T>*& node) {
        TreapNode<T>* R = node->right;
        node->right = R->left;
        R->left = node;
        node = R;
    }

    /**
     * @brief Rotates @p node right to promote its left child.
     */
    void rotate_right(TreapNode<T>*& node) {
        TreapNode<T>* L = node->left;
        node->left = L->right;
        L->right = node;
        node = L;
    }

    /**
     * @brief Splits @p node into L (all keys < @p key) and R (all keys >= @p key) using the active comparator.
     */
    void split_less(TreapNode<T>* node, TreapNode<T>*& L, TreapNode<T>*& R, const T& key) {
        if (!node) { L = R = nullptr; return; }
        if (this->isLess(node->data, key)) {
            L = node;
            split_less(node->right, L->right, R, key);
        } else {
            R = node;
            split_less(node->left, L, R->left, key);
        }
    }

    /**
     * @brief Splits @p node into L (all keys <= @p key) and R (all keys > @p key) using the active comparator.
     */
    void split_less_eq(TreapNode<T>* node, TreapNode<T>*& L, TreapNode<T>*& R, const T& key) {
        if (!node) { L = R = nullptr; return; }
        if (!this->isGreater(node->data, key)) {
            L = node;
            split_less_eq(node->right, L->right, R, key);
        } else {
            R = node;
            split_less_eq(node->left, L, R->left, key);
        }
    }

    /**
     * @brief Merges two treaps where every key in @p L is less than every key in @p R.
     * @return Root of the merged treap preserving the max-heap priority invariant.
     */
    TreapNode<T>* merge_treaps(TreapNode<T>* L, TreapNode<T>* R) {
        if (!L) return R;
        if (!R) return L;
        if (L->priority > R->priority) { 
            L->right = merge_treaps(L->right, R);
            return L;
        } else {
            R->left = merge_treaps(L, R->left);
            return R;
        }
    }

    /**
     * @brief Finds the deepest max-heap priority violation in post-order and applies one rotation.
     *
     * Re-traversing from the root on each animation step avoids capturing raw
     * pointer-to-pointer references across queued commands (zero dangling pointers).
     *
     * @return True if a rotation was performed, false when the heap property holds everywhere.
     */
    bool perform_single_heap_fix(TreapNode<T>*& node) {
        if (!node) return false;
        if (perform_single_heap_fix(node->left)) return true;
        if (perform_single_heap_fix(node->right)) return true;

        if (node->left && node->left->priority > node->priority) {
            this->setStatus("Prioridad mayor: Rotacion Derecha (sube " + formatValue(node->left->data) + ")");
            rotate_right(node);
            return true;
        }
        if (node->right && node->right->priority > node->priority) {
            this->setStatus("Prioridad mayor: Rotacion Izquierda (sube " + formatValue(node->right->data) + ")");
            rotate_left(node);
            return true;
        }
        return false;
    }

    /**
     * @brief Enqueues a heap-fix command that chains another step whenever a rotation occurs.
     */
    void enqueue_heap_fix_loop(const std::string& finalMsg) {
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, finalMsg]() -> bool {
            if (perform_single_heap_fix(root)) {
                enqueue_heap_fix_loop(finalMsg);
                return true;
            }
            this->setStatus(finalMsg);
            return false;
        }, 0.5f));
    }

    /**
     * @brief Animates BST descent, fades in the new leaf, and queues bubble-up heap rotations.
     */
    void perform_insert(T value) {
        std::string vStr = formatValue(value);
        this->enqueueStatus("Insertando " + vStr + " en Treap...");
        TreapNode<T>** currPtr = &root;

        while (*currPtr) {
            TreapNode<T>* curr = *currPtr;
            if (this->isEqual(value, curr->data)) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + vStr + " ya existe.");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.28f));
            currPtr = this->isLess(value, curr->data) ? &curr->left : &curr->right;
        }

        auto newNode = new TreapNode<T>(value, font, next_priority(), this->nodeColor);
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        int prio = newNode->priority;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));

        enqueue_heap_fix_loop("Insertado " + vStr + " (P:" + std::to_string(prio) + ").");
    }

    /**
     * @brief Deletes @p key by replacing the matched node with the merge of its two children.
     */
    TreapNode<T>* delete_node_immediate(TreapNode<T>* node, const T& key) {
        if (!node) return nullptr;
        if (this->isLess(key, node->data)) node->left = delete_node_immediate(node->left, key);
        else if (this->isGreater(key, node->data)) node->right = delete_node_immediate(node->right, key);
        else {
            TreapNode<T>* temp = merge_treaps(node->left, node->right);
            delete node;
            return temp;
        }
        return node;
    }

    /**
     * @brief Deletes @p key by splitting into (< key), (== key), (> key), freeing the middle, and merging.
     */
    TreapNode<T>* delete_with_merge_split_logic(TreapNode<T>* node, const T& key) {
        TreapNode<T> *L = nullptr, *R = nullptr, *M = nullptr, *R2 = nullptr;
        split_less(node, L, R, key);
        split_less_eq(R, M, R2, key);
        delete_tree(M);
        return merge_treaps(L, R2);
    }

    /**
     * @brief Enqueues highlights along the BST path toward @p key.
     * @param markFoundGreen If true, appends a green highlight when @p key is matched.
     * @return True if @p key exists in the treap.
     */
    bool highlight_path_to_key(TreapNode<T>* node, const T& key, sf::Color color, bool markFoundGreen = false) {
        TreapNode<T>* curr = node;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, color, 0.28f));
            if (this->isLess(key, curr->data)) curr = curr->left;
            else if (this->isGreater(key, curr->data)) curr = curr->right;
            else {
                if (markFoundGreen) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(46, 204, 113), 0.55f));
                }
                return true;
            }
        }
        return false;
    }

    /**
     * @brief Post-order recursive deallocation of all nodes in a subtree.
     */
    void delete_tree(TreapNode<T>* node) {
        if (!node) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

    /**
     * @brief Maps nodes to Reingold-Tilford tidy coordinates anchored at centerX.
     */
    void update_positions() {
        TreeLayout::computeTidyLayout<TreapNode<T>*>(
            root, nullptr,
            [](TreapNode<T>* n) { return n->left; },
            [](TreapNode<T>* n) { return n->right; },
            [](TreapNode<T>* n, sf::Vector2f pos, int /*depth*/) {
                n->visual.setTargetPosition(pos);
            },
            780.f, 100.f, hSpacing, vSpacing);
    }

    void apply_color_rec(TreapNode<T>* node, sf::Color c) {
        if (!node) return;
        node->visual.setBaseColor(c);
        apply_color_rec(node->left, c);
        apply_color_rec(node->right, c);
    }

protected:
    void applyNodeColor(sf::Color c) override {
        apply_color_rec(root, c);
    }

    /**
     * @brief Draws edges before nodes so node circles render on top of connecting lines.
     */
    void internal_draw(sf::RenderWindow& window, TreapNode<T>* node) {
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
     * @brief Returns true if any node is still interpolating toward its target position.
     */
    bool is_tree_moving(TreapNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_tree_moving(node->left) || is_tree_moving(node->right);
    }

    /**
     * @brief Advances visual interpolation and opacity animations across the subtree.
     */
    void update_animations(TreapNode<T>* node, float dt) {
        if (!node) return;
        node->visual.update(dt);
        update_animations(node->left, dt);
        update_animations(node->right, dt);
    }

    /**
     * @brief Synchronous recursive Treap insertion rotating immediately on unwind.
     */
    void insert_immediate_rec(TreapNode<T>*& node, const T& value, int prio) {
        if (!node) {
            node = new TreapNode<T>(value, font, prio, this->nodeColor);
            return;
        }
        if (this->isEqual(value, node->data)) return;
        if (this->isLess(value, node->data)) {
            insert_immediate_rec(node->left, value, prio);
            if (node->left && node->left->priority > node->priority) rotate_right(node);
        } else {
            insert_immediate_rec(node->right, value, prio);
            if (node->right && node->right->priority > node->priority) rotate_left(node);
        }
    }

public:
    auto get_root() const { return root; }
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

    /**
     * @brief Constructs an empty Treap using @p f for node labels.
     */
    Treap(const sf::Font& f) : font(f), rng(static_cast<std::uint32_t>(std::rand()) + 1u) {
        this->nodeColor = sf::Color(211, 84, 0);
    }

    void syncLayoutImmediate() override {
        update_positions();
        update_animations(root, 10.f);
    }

    void setDeterministicSeed(std::uint32_t seed) override {
        rng.seed(seed);
    }

    /**
     * @brief Captures exact (key, priority) topology in BFS order for deterministic Slide replay.
     */
    std::string serializeExtraConfig() const override {
        std::string out = "TREAP:";
        if (!root) return out;
        std::queue<TreapNode<T>*> q;
        q.push(root);
        while (!q.empty()) {
            auto* n = q.front(); q.pop();
            out += formatValue(n->data);
            out.push_back('\x1F');
            out += std::to_string(n->priority);
            out.push_back('\x1E');
            if (n->left) q.push(n->left);
            if (n->right) q.push(n->right);
        }
        return out;
    }

    /**
     * @brief Rebuilds the exact Treap snapshot with original priorities when restoring Slide base state.
     */
    void applyExtraConfig(const std::string& cfg) override {
        if (cfg.rfind("TREAP:", 0) != 0) return;
        delete_tree(root);
        root = nullptr;
        std::string payload = cfg.substr(6);
        size_t pos = 0;
        while (pos < payload.size()) {
            size_t recEnd = payload.find('\x1E', pos);
            if (recEnd == std::string::npos) break;
            std::string rec = payload.substr(pos, recEnd - pos);
            pos = recEnd + 1;
            size_t sep = rec.find('\x1F');
            if (sep == std::string::npos) continue;
            std::string keyTok = rec.substr(0, sep);
            int prio = std::atoi(rec.substr(sep + 1).c_str());
            T val{};
            if (parseValue<T>(keyTok, val)) {
                insert_immediate_rec(root, val, prio);
            }
        }
        update_positions();
        update_animations(root, 10.f);
    }

    /**
     * @brief Releases all nodes and queued commands.
     */
    ~Treap() override { clear(); }

    /**
     * @brief Enqueues an animated insertion with step-by-step heap-fix rotations.
     */
    void insert(T value) override {
        this->enqueueOperation([this, value]() {
            perform_insert(value);
        });
    }

    /**
     * @brief Inserts @p value synchronously without animation (used for bulk loading).
     */
    void insertImmediate(T value) override {
        insert_immediate_rec(root, value, next_priority());
    }

    /**
     * @brief Exports stored keys in level-order (BFS).
     */
    std::vector<std::string> exportValues() const override {
        std::vector<std::string> out;
        if (!root) return out;
        std::queue<TreapNode<T>*> q;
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
     * @brief Enqueues an animated removal using the default merge-based deletion.
     */
    void remove(T value) override { remove_standard(value); }

    /**
     * @brief Enqueues an animated deletion that merges the target node's left and right subtrees.
     */
    void remove_standard(T value) {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + " (Borrado Tradicional)...");
            bool found = highlight_path_to_key(root, value, sf::Color(243, 156, 18));
            if (!found) {
                this->enqueueStatus("Valor " + vStr + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value, vStr]() -> bool {
                root = delete_node_immediate(root, value);
                this->setStatus("Eliminado " + vStr + " (Tradicional).");
                return true;
            }, 0.5f));
        });
    }

    /**
     * @brief Enqueues an animated deletion implemented via split_less, split_less_eq, and merge_treaps.
     */
    void remove_merge_split(T value) {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + " (Borrado Split/Merge)...");
            bool found = highlight_path_to_key(root, value, sf::Color(243, 156, 18));
            if (!found) {
                this->enqueueStatus("Valor " + vStr + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value, vStr]() -> bool {
                root = delete_with_merge_split_logic(root, value);
                this->setStatus("Eliminado " + vStr + " (Split/Merge).");
                return true;
            }, 0.5f));
        });
    }

    /**
     * @brief Enqueues an animated search for @p value.
     */
    void search(T value) override {
        this->enqueueOperation([this, value]() {
            std::string vStr = formatValue(value);
            this->enqueueStatus("Buscando " + vStr + "...");
            bool found = highlight_path_to_key(root, value, sf::Color(26, 188, 156), true);
            this->enqueueStatus(found ? ("Encontrado " + vStr + "!") : ("Valor " + vStr + " no encontrado."));
        });
    }

    /**
     * @brief Cancels pending animations and frees all nodes.
     */
    void clear() override {
        this->clearQueues();
        delete_tree(root);
        root = nullptr;
        this->setStatus("Treap limpiado.");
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
            DrawUtils::drawTag(window, root->visual.getPosition() + sf::Vector2f(0.f, -56.f), "ROOT", font, this->nodeColor, root->visual.getOpacity());
        }
    }
};
