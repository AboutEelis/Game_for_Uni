#include "menu.hpp"

#include <array>
#include <string>

MainMenu::MainMenu(sf::Vector2f windowSize) {
    // Пытаемся загрузить встроенный шрифт проекта, затем системные шрифты Linux
    const std::string bundledFont = std::string(ASSETS_DIR) + "font.ttf";
    const std::array<std::string, 5> fontPaths = {
        bundledFont,
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf"
    };

    for (const std::string& path : fontPaths) {
        if (font.openFromFile(path)) {
            fontLoaded = true;
            break;
        }
    }

    const sf::Vector2f buttonSize(240.f, 60.f);
    const float centerX = (windowSize.x - buttonSize.x) / 2.f;

    playButton.setSize(buttonSize);
    playButton.setPosition({centerX, windowSize.y * 0.45f});
    playButton.setFillColor(sf::Color(56, 102, 65));
    playButton.setOutlineThickness(2.f);
    playButton.setOutlineColor(sf::Color::White);

    exitButton.setSize(buttonSize);
    exitButton.setPosition({centerX, windowSize.y * 0.60f});
    exitButton.setFillColor(sf::Color(150, 40, 40));
    exitButton.setOutlineThickness(2.f);
    exitButton.setOutlineColor(sf::Color::White);

    if (fontLoaded) {
        titleText.emplace(font, "GAME", 56);
        titleText->setFillColor(sf::Color::White);
        const sf::FloatRect titleBounds = titleText->getLocalBounds();
        titleText->setOrigin({
            titleBounds.position.x + titleBounds.size.x / 2.f,
            titleBounds.position.y + titleBounds.size.y / 2.f
        });
        titleText->setPosition({windowSize.x / 2.f, windowSize.y * 0.25f});

        playText.emplace(font, L"Играть", 28);
        playText->setFillColor(sf::Color::White);
        centerTextInRect(*playText, playButton);

        exitText.emplace(font, L"Выход", 28);
        exitText->setFillColor(sf::Color::White);
        centerTextInRect(*exitText, exitButton);
    }
}

void MainMenu::centerTextInRect(sf::Text& text, const sf::RectangleShape& rect) {
    const sf::FloatRect textBounds = text.getLocalBounds();
    text.setOrigin({
        textBounds.position.x + textBounds.size.x / 2.f,
        textBounds.position.y + textBounds.size.y / 2.f
    });

    const sf::Vector2f pos = rect.getPosition();
    const sf::Vector2f size = rect.getSize();
    text.setPosition({pos.x + size.x / 2.f, pos.y + size.y / 2.f});
}

MenuAction MainMenu::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f mousePos = window.mapPixelToCoords(mousePressed->position);

            if (playButton.getGlobalBounds().contains(mousePos)) {
                return MenuAction::Play;
            }
            if (exitButton.getGlobalBounds().contains(mousePos)) {
                return MenuAction::Exit;
            }
        }
    }

    return MenuAction::None;
}

void MainMenu::update(const sf::RenderWindow& window) {
    const sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

    if (playButton.getGlobalBounds().contains(mousePos)) {
        playButton.setFillColor(sf::Color(78, 140, 88));
    } else {
        playButton.setFillColor(sf::Color(56, 102, 65));
    }

    if (exitButton.getGlobalBounds().contains(mousePos)) {
        exitButton.setFillColor(sf::Color(190, 55, 55));
    } else {
        exitButton.setFillColor(sf::Color(150, 40, 40));
    }
}

void MainMenu::draw(sf::RenderWindow& window) const {
    window.draw(playButton);
    window.draw(exitButton);

    if (titleText) {
        window.draw(*titleText);
    }
    if (playText) {
        window.draw(*playText);
    }
    if (exitText) {
        window.draw(*exitText);
    }
}
