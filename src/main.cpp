#include <SFML/Graphics.hpp>
#include <optional>

#include "enemyManager.hpp"
#include "menu.hpp"
#include "player.hpp"

enum class GameState {
    Menu,
    Playing
};

int main() {
    const unsigned int width = 800;
    const unsigned int height = 600;
    const sf::Vector2u videoModeSize(width, height);
    const sf::Vector2f windowSize(static_cast<float>(width), static_cast<float>(height));
    sf::RenderWindow window(sf::VideoMode(videoModeSize), "SFML window");
    window.setFramerateLimit(60); // Ограничение до 60 FPS

    sf::Clock clock;
    GameState state = GameState::Menu;
    MainMenu menu(windowSize);

    Player player;
    EnemyManager enemyManager(5);
    enemyManager.setPlayer(&player);

    while (window.isOpen()) {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (state == GameState::Menu) {
                const MenuAction action = menu.handleEvent(*event, window);
                if (action == MenuAction::Play) {
                    state = GameState::Playing;
                    clock.restart();
                } else if (action == MenuAction::Exit) {
                    window.close();
                }
            }
        }

        const float dt = clock.restart().asSeconds();

        if (state == GameState::Menu) {
            menu.update(window);

            window.clear(sf::Color(35, 45, 38, 255));
            menu.draw(window);
        } else {
            player.update(dt, windowSize);
            enemyManager.update(dt);

            window.clear(sf::Color(106, 153, 78, 255));
            player.draw(window);
            enemyManager.draw(window);
        }

        window.display();
    }

    return 0;
}

