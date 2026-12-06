#include <SFML/Graphics.hpp>
#include <memory>
#include <optional>

#include "game.hpp"
#include "menu.hpp"

enum class AppState {
    Menu,
    Playing
};

int main() {
    // Create the main window
    const unsigned int width = 1280;
    const unsigned int height = 720;
    const sf::Vector2f windowSize(static_cast<float>(width), static_cast<float>(height));
    sf::RenderWindow window(sf::VideoMode({width, height}), "SFML window");
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);

    sf::Clock clock;
    AppState state = AppState::Menu;
    MainMenu menu(windowSize);
    float selectedMatchDuration = menu.getSelectedDuration();
    std::unique_ptr<Game> game;

    // Start the game loop
    while (window.isOpen()) {
        // 1. Process events
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }

            if (state == AppState::Menu) {
                const MenuAction action = menu.handleEvent(*event, window);
                if (action == MenuAction::Play) {
                    selectedMatchDuration = menu.getSelectedDuration();
                    game = std::make_unique<Game>(selectedMatchDuration);
                    state = AppState::Playing;
                    clock.restart();
                } else if (action == MenuAction::Exit) {
                    window.close();
                }
            } else if (game) {
                game->handleEvent(*event);
            }
        }

        // 2. Update & 3. Window display
        const float dt = clock.restart().asSeconds();

        if (state == AppState::Menu) {
            menu.update(window);
            window.clear(sf::Color(35, 45, 38, 255));
            menu.draw(window);
        } else if (game) {
            game->update(dt, windowSize);

            if (game->wantsQuit()) {
                game.reset();
                state = AppState::Menu;
                menu.update(window);
                window.clear(sf::Color(35, 45, 38, 255));
                menu.draw(window);
            } else {
                if (game->wantsRestart()) {
                    game = std::make_unique<Game>(selectedMatchDuration);
                    clock.restart();
                }
                window.clear(sf::Color(106, 153, 78, 255));
                game->draw(window);
            }
        }

        window.display();
    }
}
