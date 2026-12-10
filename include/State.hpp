/**
 * @file State.hpp
 * @brief Abstract State interface and StateID enum for application screen transitions.
 */

#pragma once
#include <SFML/Graphics.hpp>

/**
 * @brief Identifiers for every application screen and special control transitions.
 *
 * StateID::None indicates no transition; StateID::Exit requests closing the application.
 */
enum class StateID {
    None,
    MainMenu,
    BSTVisualizer,
    AVLVisualizer,
    TreapVisualizer,
    HeapVisualizer,
    HashTableVisualizer,
    DoubleLinkedListVisualizer,
    CircularDLLVisualizer,
    SingleLinkedListVisualizer,
    ArrayVisualizer,
    StackVisualizer,
    QueueVisualizer,
    BSTArrayVisualizer,
    GraphVisualizer,
    SortingVisualizer,
    Exit
};

/**
 * @brief Abstract base class for all screens managed by Visualizer.
 */
class State {
public:
    virtual ~State() = default;

    /**
     * @brief Processes a single SFML input/window event.
     * @return Next StateID to transition to, or StateID::None to stay in this state.
     */
    virtual StateID handleEvents(sf::RenderWindow& window, const sf::Event& event) = 0;

    /**
     * @brief Advances state logic, animations, and ImGui UI by @p dt seconds.
     * @return Next StateID to transition to, or StateID::None to stay in this state.
     */
    virtual StateID update(float dt) = 0;

    /**
     * @brief Draws the state's SFML scene into @p window (ImGui is rendered afterwards by Visualizer).
     */
    virtual void render(sf::RenderWindow& window) = 0;
};
