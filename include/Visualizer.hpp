/**
 * @file Visualizer.hpp
 * @brief Finite State Machine (FSM) context that owns the active State and switches screens by StateID.
 */

#pragma once
#include <SFML/Graphics.hpp>
#include <imgui.h>
#include <imgui-SFML.h>
#include <functional>
#include <memory>
#include <algorithm>
#include "State.hpp"
#include "States/MainMenuState.hpp"
#include "States/BSTState.hpp"
#include "States/AVLState.hpp"
#include "States/TreapState.hpp"
#include "States/DoubleLinkedListState.hpp"
#include "States/CircularDLLState.hpp"
#include "States/SingleLinkedListState.hpp"
#include "States/ArrayState.hpp"
#include "States/StackState.hpp"
#include "States/QueueState.hpp"
#include "States/BSTAState.hpp"
#include "States/HeapState.hpp"
#include "States/HashTableState.hpp"
#include "States/GraphState.hpp"
#include "States/SortingState.hpp"

/**
 * @brief Top-level application controller managing the active State lifecycle and transitions.
 * @tparam T Default element type parameter retained for comparator configuration.
 */
template <typename T>
class Visualizer {
private:
    std::unique_ptr<State> current_state;
    std::function<bool(T, T)> cmp;

    /**
     * @brief Destroys the current state and instantiates the state matching @p id.
     * @param id Target state identifier.
     * @param font Shared SFML font passed to visualizer states.
     */
    void changeState(StateID id, const sf::Font& font) {
        // Destroy the previous state cleanly before constructing the new one.
        current_state.reset();
        switch (id) {
            case StateID::MainMenu:
                current_state = std::make_unique<MainMenuState>();
                break;
            case StateID::BSTVisualizer:
                current_state = std::make_unique<BSTState>(font);
                break;
            case StateID::AVLVisualizer:
                current_state = std::make_unique<AVLState>(font);
                break;
            case StateID::TreapVisualizer:
                current_state = std::make_unique<TreapState>(font);
                break;
            case StateID::BSTArrayVisualizer:
                current_state = std::make_unique<BSTAState>(font);
                break;
            case StateID::HeapVisualizer:
                current_state = std::make_unique<HeapState>(font);
                break;
            case StateID::HashTableVisualizer:
                current_state = std::make_unique<HashTableState>(font);
                break;
            case StateID::GraphVisualizer:
                current_state = std::make_unique<GraphState>(font);
                break;
            case StateID::ArrayVisualizer:
                current_state = std::make_unique<ArrayState>(font);
                break;
            case StateID::StackVisualizer:
                current_state = std::make_unique<StackState>(font);
                break;
            case StateID::QueueVisualizer:
                current_state = std::make_unique<QueueState>(font);
                break;
            case StateID::SingleLinkedListVisualizer:
                current_state = std::make_unique<SingleLinkedListState>(font);
                break;
            case StateID::DoubleLinkedListVisualizer:
                current_state = std::make_unique<DoubleLinkedListState>(font);
                break;
            case StateID::CircularDLLVisualizer:
                current_state = std::make_unique<CircularDLLState>(font);
                break;
            case StateID::SortingVisualizer:
                current_state = std::make_unique<SortingState>(font);
                break;
            default:
                break;
        }
    }

public:
    /** @brief Constructs the visualizer with no active state (lazily enters MainMenu on first frame). */
    Visualizer(std::function<bool(T, T)> CMP) : current_state(nullptr), cmp(CMP) {}

    /** @brief Explicitly releases the active state before member teardown. */
    ~Visualizer() { current_state.reset(); }

    /**
     * @brief Forwards an SFML event to the active state and closes the window if Exit is requested.
     */
    void handle_events(sf::RenderWindow& window, const sf::Event& event) {
        if (current_state) {
            StateID next = current_state->handleEvents(window, event);
            if (next == StateID::Exit) window.close();
        }
    }

    /**
     * @brief Advances ImGui and the active state by one frame, processes state transitions, and renders.
     */
    void update_and_run(sf::RenderWindow& window, sf::Clock& delta_clock, const sf::Font& font) {
        sf::Time elapsed = delta_clock.restart();
        ImGui::SFML::Update(window, elapsed);

        // Lazily initialize to the main menu on the first frame.
        if (!current_state) {
            changeState(StateID::MainMenu, font);
        }

        // Clamp delta time to 50 ms so window drags or frame stalls do not cause huge animation jumps.
        float dt = std::min(elapsed.asSeconds(), 0.05f);
        StateID next = current_state->update(dt);

        if (next != StateID::None) {
            if (next == StateID::Exit) {
                current_state.reset();
                window.close();
                return;
            }
            changeState(next, font);
        }

        if (current_state) {
            current_state->render(window);
        }
        ImGui::SFML::Render(window);
    }
};
