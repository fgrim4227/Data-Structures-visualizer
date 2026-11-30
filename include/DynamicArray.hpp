#pragma once
#include "Data_Structure.hpp"
#include "DrawUtils.hpp"
#include <vector>
#include <memory>
#include <string>

template <typename T>
class DynamicArray : public DataStructure<T> {
private:
    struct ArrayItem {
        T data;
        std::unique_ptr<VisualNode> visual;
    };

    std::vector<ArrayItem> items;
    size_t capacity = 4;
    const sf::Font& font;

    void refresh_indices() {
        for (size_t i = 0; i < items.size(); ++i) {
            items[i].visual->setSubString("[" + std::to_string(i) + "]");
        }
    }

    void ensure_capacity() {
        if (items.size() >= capacity) {
            capacity *= 2;
            this->setStatus("Capacidad llena: redimensionado a " + std::to_string(capacity) + " espacios.");
        }
    }

    void perform_push_back(T value) {
        this->enqueueStatus("Insertando " + std::to_string(value) + " al final (push_back)...");
        ensure_capacity();
        ArrayItem item;
        item.data = value;
        item.visual = std::make_unique<VisualNode>(std::to_string(value), font, sf::Vector2f(72.f, 56.f), sf::Color(22, 160, 133));
        item.visual->setSubString("[" + std::to_string(items.size()) + "]");
        item.visual->setOpacity(0);
        VisualNode* rawPtr = item.visual.get();
        items.push_back(std::move(item));

        this->enqueueCommand(std::make_unique<FadeInCommand>(rawPtr, 0.35f));
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(rawPtr, sf::Color(46, 204, 113), 0.25f));
        this->enqueueStatus("Insertado " + std::to_string(value) + " en indice [" + std::to_string(items.size() - 1) + "].");
    }

    void perform_insert_at(int index, T value) {
        if (index < 0 || static_cast<size_t>(index) > items.size()) {
            this->enqueueStatus("Indice invalido (" + std::to_string(index) + "). Rango: 0.." + std::to_string(items.size()));
            return;
        }
        if (static_cast<size_t>(index) == items.size()) {
            perform_push_back(value);
            return;
        }

        this->enqueueStatus("Desplazando elementos desde [" + std::to_string(index) + "] hacia la derecha...");
        for (int i = static_cast<int>(items.size()) - 1; i >= index; --i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(241, 196, 15), 0.2f));
        }

        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, index, value]() -> bool {
            ensure_capacity();
            ArrayItem item;
            item.data = value;
            item.visual = std::make_unique<VisualNode>(std::to_string(value), font, sf::Vector2f(72.f, 56.f), sf::Color(22, 160, 133));
            item.visual->setOpacity(255);
            items.insert(items.begin() + index, std::move(item));
            refresh_indices();
            this->setStatus("Insertado " + std::to_string(value) + " en indice [" + std::to_string(index) + "].");
            return true;
        }, 0.45f));
    }

    void perform_remove_at(int index) {
        if (index < 0 || static_cast<size_t>(index) >= items.size()) {
            this->enqueueStatus("Indice invalido (" + std::to_string(index) + ").");
            return;
        }
        T val = items[index].data;
        this->enqueueStatus("Eliminando elemento " + std::to_string(val) + " en [" + std::to_string(index) + "]...");
        this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[index].visual.get(), sf::Color(243, 156, 18), 0.35f));
        this->enqueueCommand(std::make_unique<FadeOutCommand>(items[index].visual.get(), 0.25f));
        this->enqueueCommand(std::make_unique<TweenStepCommand>([this, index, val]() -> bool {
            if (static_cast<size_t>(index) < items.size()) {
                items.erase(items.begin() + index);
                refresh_indices();
                this->setStatus("Eliminado " + std::to_string(val) + " y compactado el arreglo.");
            }
            return true;
        }, 0.45f));
    }

    void perform_remove_value(T value) {
        this->enqueueStatus("Buscando " + std::to_string(value) + " para eliminar...");
        for (size_t i = 0; i < items.size(); ++i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(243, 156, 18), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<FadeOutCommand>(items[i].visual.get(), 0.25f));
                this->enqueueCommand(std::make_unique<TweenStepCommand>([this, i, value]() -> bool {
                    if (i < items.size()) {
                        items.erase(items.begin() + i);
                        refresh_indices();
                        this->setStatus("Eliminado " + std::to_string(value) + " de indice [" + std::to_string(i) + "].");
                    }
                    return true;
                }, 0.45f));
                return;
            }
        }
        this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
    }

    void perform_search(T value) {
        this->enqueueStatus("Busqueda lineal de " + std::to_string(value) + "...");
        for (size_t i = 0; i < items.size(); ++i) {
            this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(26, 188, 156), 0.25f));
            if (items[i].data == value) {
                this->enqueueCommand(std::make_unique<HighlightNodeCommand>(items[i].visual.get(), sf::Color(46, 204, 113), 0.55f));
                this->enqueueStatus("Encontrado " + std::to_string(value) + " en indice [" + std::to_string(i) + "]!");
                return;
            }
        }
        this->enqueueStatus("Valor " + std::to_string(value) + " no encontrado.");
    }

    void update_positions() {
        float cellStep = 82.f;
        float totalW = (static_cast<float>(capacity) - 1.f) * cellStep;
        float startX = 760.f - totalW / 2.f;
        float y = 340.f;

        for (size_t i = 0; i < items.size(); ++i) {
            items[i].visual->setTargetPosition({startX + i * cellStep, y});
        }
    }

    bool is_moving() const {
        for (const auto& item : items) {
            if (item.visual && item.visual->isMoving()) return true;
        }
        return false;
    }

public:
    size_t getSize() const { return items.size(); }
    size_t getCapacity() const { return capacity; }

    DynamicArray(const sf::Font& f) : font(f) {}
    ~DynamicArray() override { clear(); }

    void insert(T value) override {
        this->enqueueOperation([this, value]() { perform_push_back(value); });
    }

    void insert_at(int index, T value) {
        this->enqueueOperation([this, index, value]() { perform_insert_at(index, value); });
    }

    void remove_at(int index) {
        this->enqueueOperation([this, index]() { perform_remove_at(index); });
    }

    void pop_back() {
        this->enqueueOperation([this]() {
            if (items.empty()) {
                this->enqueueStatus("El arreglo esta vacio.");
                return;
            }
            perform_remove_at(static_cast<int>(items.size()) - 1);
        });
    }

    void remove(T value) override {
        this->enqueueOperation([this, value]() { perform_remove_value(value); });
    }

    void search(T value) override {
        this->enqueueOperation([this, value]() { perform_search(value); });
    }

    void clear() override {
        this->clearQueues();
        items.clear();
        capacity = 4;
        this->setStatus("Arreglo limpiado (capacidad reiniciada a 4).");
    }

    void update(float dt) override {
        for (auto& item : items) {
            if (item.visual) item.visual->update(dt);
        }
        if (!is_moving()) {
            this->processNextOperationIfIdle();
        }
    }

    void draw(sf::RenderWindow& window) override {
        update_positions();

        float cellStep = 82.f;
        float totalW = (static_cast<float>(capacity) - 1.f) * cellStep;
        float startX = 760.f - totalW / 2.f;
        float y = 340.f;

        // Encabezado informativo
        sf::Text info(font, "Arreglo Dinamico Contiguo  |  Size: " + std::to_string(items.size()) + "  |  Capacity: " + std::to_string(capacity), 17);
        sf::FloatRect ib = info.getLocalBounds();
        info.setOrigin({ib.position.x + ib.size.x / 2.f, ib.position.y + ib.size.y / 2.f});
        info.setPosition({760.f, y - 85.f});
        info.setFillColor(sf::Color(175, 225, 215));
        window.draw(info);

        // Dibujar todas las ranuras de capacidad reservada (fondo vacío)
        for (size_t i = 0; i < capacity; ++i) {
            sf::Vector2f pos(startX + i * cellStep, y);
            sf::RectangleShape slotRect({72.f, 56.f});
            slotRect.setOrigin({36.f, 28.f});
            slotRect.setPosition(pos);
            slotRect.setFillColor(sf::Color(32, 36, 48));
            slotRect.setOutlineThickness(2.f);
            slotRect.setOutlineColor(sf::Color(70, 82, 104));
            window.draw(slotRect);

            if (i >= items.size()) {
                sf::Text idxTxt(font, "[" + std::to_string(i) + "]", 12);
                sf::FloatRect b = idxTxt.getLocalBounds();
                idxTxt.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
                idxTxt.setPosition({pos.x, pos.y + 42.f});
                idxTxt.setFillColor(sf::Color(120, 130, 150));
                window.draw(idxTxt);
            }
        }

        // Dibujar elementos activos
        for (const auto& item : items) {
            if (item.visual && item.visual->getOpacity() > 0) {
                window.draw(*item.visual);
            }
        }
    }
};
