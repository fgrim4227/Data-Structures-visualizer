#pragma once
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <algorithm>

class CameraController {
private:
    sf::View view;
    sf::Vector2f defaultCenter;
    sf::Vector2f defaultSize;
    float currentZoom = 1.0f;
    bool isDragging = false;
    sf::Vector2f lastMousePos{0.f, 0.f};

public:
    CameraController(sf::Vector2f center = {540.f, 360.f}, sf::Vector2f size = {1280.f, 760.f})
        : defaultCenter(center), defaultSize(size) {
        reset();
    }

    void reset() {
        currentZoom = 1.0f;
        view.setSize(defaultSize);
        view.setCenter(defaultCenter);
    }

    void handleEvent(sf::RenderWindow& window, const sf::Event& event) {
        if (const auto* resized = event.getIf<sf::Event::Resized>()) {
            defaultSize = {static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)};
            view.setSize({defaultSize.x * currentZoom, defaultSize.y * currentZoom});
        }

        if (ImGui::GetIO().WantCaptureMouse) return;

        if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                float factor = (wheel->delta > 0) ? 0.9f : 1.1f;
                float nextZoom = std::clamp(currentZoom * factor, 0.25f, 4.0f);
                float appliedFactor = nextZoom / currentZoom;
                currentZoom = nextZoom;
                view.zoom(appliedFactor);
            }
        }

        if (const auto* btn = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (btn->button == sf::Mouse::Button::Right) {
                isDragging = true;
                lastMousePos = window.mapPixelToCoords(btn->position, view);
            }
        }

        if (const auto* btn = event.getIf<sf::Event::MouseButtonReleased>()) {
            if (btn->button == sf::Mouse::Button::Right) {
                isDragging = false;
            }
        }

        if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
            if (isDragging) {
                sf::Vector2f currentPos = window.mapPixelToCoords(moved->position, view);
                view.move(lastMousePos - currentPos);
                lastMousePos = window.mapPixelToCoords(moved->position, view);
            }
        }
    }

    const sf::View& getView() const { return view; }
    float getZoom() const { return currentZoom; }
};
