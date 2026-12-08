#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <cstddef>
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
    float getSelectedDuration() const;

private:
    sf::Font font;
    bool fontLoaded = false;

    sf::Texture backgroundTexture;
    std::optional<sf::Sprite> backgroundSprite;
    bool backgroundLoaded = false;

    sf::RectangleShape menuPanel;

    std::array<float, 3> durationOptions{180.f, 300.f, 600.f};
    std::size_t selectedDurationIndex = 1;
    std::array<sf::RectangleShape, 3> durationButtons;
    std::optional<sf::Text> durationLabel;
    std::array<std::optional<sf::Text>, 3> durationTexts;

    sf::RectangleShape playButton;
    sf::RectangleShape exitButton;

    std::optional<sf::Text> titleText;
    std::optional<sf::Text> playText;
    std::optional<sf::Text> exitText;

    void centerTextInRect(sf::Text& text, const sf::RectangleShape& rect);
};
