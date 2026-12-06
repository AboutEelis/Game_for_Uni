#include <SFML/Graphics.hpp>
#include <memory>
#include "game.hpp"

int main() {
    // Create the main window
    const unsigned int width = 1280;
    const unsigned int height = 720;
    const sf::Vector2f windowSize(static_cast<float>(width), static_cast<float>(height));
    sf::RenderWindow window(sf::VideoMode({width, height}), "SFML window");

    window.setKeyRepeatEnabled(false);
    sf::Clock clock;
    auto game = std::make_unique<Game>(windowSize);

    // Start the game loop
    while (window.isOpen()) {
    

        // 1.Process events
        while (const std::optional event = window.pollEvent()) {
            game->handleEvent(*event);

            // Close window: exit
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        // 2.Update
        const float dt = clock.restart().asSeconds();
        game->update(dt, windowSize);

        if (game->wantsQuit())
            window.close();  // позже здесь будет переход в главное меню

        if (game->wantsRestart()) {
            game = std::make_unique<Game>(windowSize);  // новая игра с нуля
            clock.restart();
        }

        // 3.Window dispay
        window.clear(sf::Color(106, 153, 78, 255));

        game->draw(window);
        window.display();
    }
}