#pragma once

#include <SFML/Graphics.hpp>
#include <optional>

enum class MenuAction {
    None,
    Play,
    Exit
};

class MainMenu {
public:
    explicit MainMenu(sf::Vector2f windowSize);

    MenuAction handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    void update(const sf::RenderWindow& window);
    void draw(sf::RenderWindow& window) const;

private:
    sf::Font font;
    bool fontLoaded = false;

    sf::RectangleShape playButton;
    sf::RectangleShape exitButton;

    std::optional<sf::Text> titleText;
    std::optional<sf::Text> playText;
    std::optional<sf::Text> exitText;

    void centerTextInRect(sf::Text& text, const sf::RectangleShape& rect);
};
