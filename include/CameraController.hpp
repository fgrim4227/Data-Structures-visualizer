/**
 * @file CameraController.hpp
 * @brief 2D camera (sf::View) with mouse-wheel zoom, right-drag panning and resize handling.
 *
 * Each visualizer owns a CameraController and renders its world using
 * getView(). Mouse input is ignored while ImGui has focus so the UI panels
 * do not move the scene.
 */
#pragma once
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <algorithm>

/**
 * @brief Owns an sf::View and updates it from SFML window events.
 */
class CameraController {
private:
    sf::View view;
    sf::Vector2f defaultCenter;
    sf::Vector2f defaultSize;
    float currentZoom = 1.0f;          ///< Accumulated zoom factor (1 = no zoom), clamped to [0.25, 4].
    bool isDragging = false;
    sf::Vector2f lastMousePos{0.f, 0.f}; ///< Last drag position in world coordinates.

public:
    /**
     * @brief Creates the camera with an initial center and view size.
     */
    CameraController(sf::Vector2f center = {540.f, 360.f}, sf::Vector2f size = {1280.f, 760.f})
        : defaultCenter(center), defaultSize(size) {
        reset();
    }

    /** @brief Restores the default center and removes any zoom. */
    void reset() {
        currentZoom = 1.0f;
        view.setSize(defaultSize);
        view.setCenter(defaultCenter);
    }

    /** @brief Updates the default camera center (e.g., centering on canvas in Slide Mode). */
    void setDefaultCenter(sf::Vector2f center, bool snapNow = true) {
        defaultCenter = center;
        if (snapNow) {
            view.setCenter(defaultCenter);
        }
    }

    /**
     * @brief Processes resize, wheel zoom and right-button drag events.
     * @param window Needed to convert pixel positions to world coordinates.
     */
    void handleEvent(sf::RenderWindow& window, const sf::Event& event) {
        // Resize is handled even when ImGui owns the mouse; keep the current zoom applied.
        if (const auto* resized = event.getIf<sf::Event::Resized>()) {
            defaultSize = {static_cast<float>(resized->size.x), static_cast<float>(resized->size.y)};
            view.setSize({defaultSize.x * currentZoom, defaultSize.y * currentZoom});
        }

        // Do not pan/zoom the scene while the cursor is over an ImGui window.
        if (ImGui::GetIO().WantCaptureMouse) return;

        if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
            if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
                float factor = (wheel->delta > 0) ? 0.9f : 1.1f;
                // Clamp the total zoom, then apply only the relative factor actually allowed.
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
                // Move the view by the world-space delta so the point under the cursor stays fixed.
                sf::Vector2f currentPos = window.mapPixelToCoords(moved->position, view);
                view.move(lastMousePos - currentPos);
                // Re-map after moving, since the view (and thus the mapping) has changed.
                lastMousePos = window.mapPixelToCoords(moved->position, view);
            }
        }
    }

    const sf::View& getView() const { return view; }
    float getZoom() const { return currentZoom; }
};
