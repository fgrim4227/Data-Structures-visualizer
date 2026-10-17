#pragma once
#include "Data_Structure.hpp"
#include <cstdlib>
#include <vector>
#include <string>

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
          visual(std::to_string(val) + "| P: " + std::to_string(priority), font, 45.f, sf::Color(200, 80, 20)) {}
};

template <typename T>
class Treap : public DataStructure<T> {
private:
    TreapNode<T>* root = nullptr;
    const sf::Font& font;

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
        std::vector<TreapNode<T>**> path;
        TreapNode<T>** currPtr = &root;

        while (*currPtr) {
            TreapNode<T>* curr = *currPtr;
            if (value == curr->data) return;
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, sf::Color::Red, 0.3f));
            path.push_back(currPtr);
            if (value < curr->data) currPtr = &curr->left;
            else currPtr = &curr->right;
        }

        // Creamos el nodo en su posición de hoja con el color naranja original del Treap
        auto newNode = new TreapNode<T>(value, font);
        newNode->visual.setOpacity(0);
        *currPtr = newNode;
        this->enqueueCommand(std::make_unique<FadeInCommand>(&newNode->visual, 0.4f));

        // Subimos por el camino haciendo las rotaciones por prioridad paso a paso con su Tween
        for (auto it = path.rbegin(); it != path.rend(); ++it) {
            TreapNode<T>** slot = *it;
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, slot]() -> bool {
                TreapNode<T>*& n = *slot;
                if (!n) return false;
                if (n->left && n->left->priority > n->priority) {
                    rotate_right(n);
                    return true;
                }
                if (n->right && n->right->priority > n->priority) {
                    rotate_left(n);
                    return true;
                }
                return false;
            }, 0.5f));
        }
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

    void highlight_path_to_key(TreapNode<T>* node, T key, sf::Color color) {
        TreapNode<T>* curr = node;
        while (curr) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(&curr->visual, color, 0.3f));
            if (key < curr->data) curr = curr->left;
            else if (key > curr->data) curr = curr->right;
            else break;
        }
    }

    void delete_tree(TreapNode<T>* node) {
        if (!node) return;
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }

    void update_positions(TreapNode<T>* node, float x, float y, float hOffset) {
        if (!node) return;
        node->visual.setTargetPosition(sf::Vector2f(x, y));
        update_positions(node->left, x - hOffset, y + 100.f, hOffset / 2.0f);
        update_positions(node->right, x + hOffset, y + 100.f, hOffset / 2.0f);
    }

    void internal_draw(sf::RenderWindow& window, TreapNode<T>* node) {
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
            highlight_path_to_key(root, value, sf::Color(255, 165, 0));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = delete_node_immediate(root, value);
                return true;
            }, 0.5f));
        });
    }

    void remove_merge_split(T value) {
        this->enqueueOperation([this, value]() {
            highlight_path_to_key(root, value, sf::Color(255, 165, 0));
            this->enqueueCommand(std::make_unique<TweenStepCommand>([this, value]() -> bool {
                root = delete_with_merge_split_logic(root, value);
                return true;
            }, 0.5f));
        });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() {
            highlight_path_to_key(root, value, sf::Color::Cyan);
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
        update_positions(root, 480.f, 70.f, 260.f);
        internal_draw(window, root);
    }
};
