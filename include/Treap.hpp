#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include <cstdlib>
#include <vector>
#include <string>
#include <unordered_map>

template <typename T>
struct TreapNode {
    T data;
    int priority;
    TreapNode* left = nullptr;
    TreapNode* right = nullptr;
    VisualNode visual;

    TreapNode(T val, const sf::Font& font) 
        : data(val), 
          priority(std::rand() % 1000), 
          visual(std::to_string(val), font, 40.f, sf::Color(211, 84, 0)) {
        visual.setSubString("P:" + std::to_string(priority));
    }
};

template <typename T>
class Treap : public DataStructure<T> {
private:
    TreapNode<T>* root = nullptr;
    const sf::Font& font;
    float hSpacing = 86.f;
    float vSpacing = 100.f;

    void rotate_left(TreapNode<T>*& node) {
        TreapNode<T>* R = node->right;
        node->right = R->left;
        R->left = node;
        node = R;
    }

    void rotate_right(TreapNode<T>*& node) {
        TreapNode<T>* L = node->left;
        node->left = L->right;
        L->right = node;
        node = L;
    }

    void split_treap(TreapNode<T>* node, TreapNode<T>*& L, TreapNode<T>*& R, T key) {
        if (!node) { L = R = nullptr; return; }
        if (key > node->data) {
            L = node;
            split_treap(node->right, L->right, R, key);
        } else {
            R = node;
            split_treap(node->left, L, R->left, key);
        }
    }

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

    void perform_insert(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " en Treap...");
        std::vector<TreapNode<T>**> path;
        TreapNode<T>** currPtr = &root;

        while (*currPtr) {
            TreapNode<T>* curr = *currPtr;
            if (value == curr->data) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(241, 196, 15), 0.35f));
                this->enqueueStatus("El valor " + std::to_string(value) + " ya existe.");
                return;
            }
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(231, 76, 60), 0.28f));
            path.push_back(currPtr);
            if (value < curr->data) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        auto newNode = new TreapNode<T>(value, font);
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        int prio = newNode->priority;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.38f));

        // Subimos por el camino rotando por propiedad de Max-Heap (prioridad) paso a paso
        for (auto it = path.rbegin(); it != path.rend(); ++it) {
            TreapNode<T>** slot = *it;
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, slot]() -> bool {
                TreapNode<T>*& n = *slot;
                if (!n) return false;
                if (n->left && n->left->priority > n->priority) {
                    this->setStatus("Prioridad mayor: Rotacion Derecha (sube " + std::to_string(n->left->data) + ")");
                    rotate_right(n);
                    return true;
                }
                if (n->right && n->right->priority > n->priority) {
                    this->setStatus("Prioridad mayor: Rotacion Izquierda (sube " + std::to_string(n->right->data) + ")");
                    rotate_left(n);
                    return true;
                }
                return false;
            }, 0.5f));
        }

        this->enqueueStatus("Insertado " + std::to_string(value) + " (P:" + std::to_string(prio) + ").");
    }

    TreapNode<T>* delete_node_immediate(TreapNode<T>* node, T key) {
        if (!node) return nullptr;
        if (key < node->data) node->left = delete_node_immediate(node->left, key);
        else if (key > node->data) node->right = delete_node_immediate(node->right, key);
        else {
            TreapNode<T>* temp = merge_treaps(node->left, node->right);
            delete node;
            return temp;
        }
        return node;
    }

    TreapNode<T>* delete_with_merge_split_logic(TreapNode<T>* node, T key) {
        TreapNode<T> *L = nullptr, *R = nullptr, *M = nullptr;
        split_treap(node, L, R, key);
        split_treap(R, M, R, key + 1); 
        if (M) delete M;
        return merge_treaps(L, R);
    }

    bool highlight_path_to_key(TreapNode<T>* node, T key, sf::Color color, bool markFoundGreen = false) {
        TreapNode<T>* curr = node;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, color, 0.28f));
            if (key < curr->data) curr = curr->left;
            else if (key > curr->data) curr = curr->right;
            else {
                if (markFoundGreen) {
                    this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color(46, 204, 113), 0.55f));
                }
                return true;
            }
        }
        return false;
    }

    void delete_tree(TreapNode<T>* node) {
        if (!node) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

    void assign_inorder_indices(TreapNode<T>* node, int depth, int& counter,
                                std::unordered_map<TreapNode<T>*, std::pair<int, int>>& coords) {
        if (!node) return;
        assign_inorder_indices(node->left, depth + 1, counter, coords);
        coords[node] = {counter++, depth};
        assign_inorder_indices(node->right, depth + 1, counter, coords);
    }

    void update_positions() {
        if (!root) return;
        std::unordered_map<TreapNode<T>*, std::pair<int, int>> coords;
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

    bool is_tree_moving(TreapNode<T>* node) const {
        if (!node) return false;
        if (node->visual.isMoving()) return true;
        return is_tree_moving(node->left) || is_tree_moving(node->right);
    }

    void update_animations(TreapNode<T>* node, float dt) {
        if (!node) return;
        node->visual.update(dt);
        update_animations(node->left, dt);
        update_animations(node->right, dt);
    }

public:
    auto get_root() const { return root; }
    float& getHSpacing() { return hSpacing; }
    float& getVSpacing() { return vSpacing; }

    Treap(const sf::Font& f) : font(f) {}
    ~Treap() override { clear(); }

    void insert(T value) override {
        this->enqueueOperation([this, value]() {
            perform_insert(value);
        });
    }

    void remove(T value) override { remove_standard(value); }

    void remove_standard(T value) {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + " (Borrado Tradicional)...");
            bool found = highlight_path_to_key(root, value, sf::Color(243, 156, 18));
            if (!found) {
                this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = delete_node_immediate(root, value);
                this->setStatus("Eliminado " + std::to_string(value) + " (Tradicional).");
                return true;
            }, 0.5f));
        });
    }

    void remove_merge_split(T value) {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + " (Borrado Split/Merge)...");
            bool found = highlight_path_to_key(root, value, sf::Color(243, 156, 18));
            if (!found) {
                this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
                return;
            }
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = delete_with_merge_split_logic(root, value);
                this->setStatus("Eliminado " + std::to_string(value) + " (Split/Merge).");
                return true;
            }, 0.5f));
        });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() {
            this->enqueueStatus("Buscando " + std::to_string(value) + "...");
            bool found = highlight_path_to_key(root, value, sf::Color(26, 188, 156), true);
            this->enqueueStatus(found ? ("Encontrado " + std::to_string(value) + "!") : ("Valor " + std::to_string(value) + " no encontrado."));
        });
    }

    void clear() override {
        this->clearQueues();
        delete_tree(root);
        root = nullptr;
        this->setStatus("Treap limpiado.");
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
            DrawUtils::drawTag(window, root->visual.getPosition() + sf::Vector2f(0.f, -56.f), "ROOT", font, sf::Color(211, 84, 0), root->visual.getOpacity());
        }
    }
};
