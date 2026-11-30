#include <iostream>
#include <cstdlib>
#include <ctime>
#include "Visualizer.hpp"
#include "UIUtils.hpp"

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    sf::RenderWindow main_window(sf::VideoMode({1280, 760}), "Data Structures Visualizer", sf::Style::Default);
    main_window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(main_window)) {
        std::cerr << "Error inicializando ImGui-SFML" << std::endl;
        return -1;
    }

    UIUtils::applyModernTheme();

    sf::Font font;
    if (!font.openFromFile("assets/arial.ttf")) {
        if (!font.openFromFile("../assets/arial.ttf")) {
            std::cerr << "Error: No se pudo cargar assets/arial.ttf" << std::endl;
            ImGui::SFML::Shutdown();
            return -1;
        }
    }

    auto cmp = [](int a, int b) { return a > b; };
    Visualizer<int> app(cmp);

    sf::Clock deltaClock;

    while (main_window.isOpen())
    {
        while (const std::optional event = main_window.pollEvent())
        {
            ImGui::SFML::ProcessEvent(main_window, *event);
            app.handle_events(main_window, *event);
            if (event->is<sf::Event::Closed>()) {
                main_window.close();
            }
        }

        main_window.clear(sf::Color(22, 25, 34));
        app.update_and_run(main_window, deltaClock, font);
        main_window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}
