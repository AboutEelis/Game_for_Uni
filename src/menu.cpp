#include "menu.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <string>

MainMenu::MainMenu(sf::Vector2f windowSize) {
    if (backgroundTexture.loadFromFile(std::string(ASSETS_DIR) + "menu_bg.jpg")) {
        backgroundLoaded = true;
        backgroundTexture.setSmooth(true);

        const sf::Vector2u texSize = backgroundTexture.getSize();
        const float texW = static_cast<float>(texSize.x);
        const float texH = static_cast<float>(texSize.y);
        const float scale = std::max(windowSize.x / texW, windowSize.y / texH);

        backgroundSprite.emplace(backgroundTexture);
        backgroundSprite->setScale({scale, scale});
        backgroundSprite->setPosition({
            (windowSize.x - texW * scale) / 2.f,
            (windowSize.y - texH * scale) / 2.f
        });
    } else {
        std::cerr << "Не удалось загрузить assets/menu_bg.jpg\n";
    }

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

    constexpr float panelWidth = 540.f;
    constexpr float panelHeight = 142.f;
    const float panelX = (windowSize.x - panelWidth) / 2.f;
    const float panelY = windowSize.y - 162.f;

    menuPanel.setSize({panelWidth, panelHeight});
    menuPanel.setPosition({panelX, panelY});
    menuPanel.setFillColor(sf::Color(18, 10, 14, 195));
    menuPanel.setOutlineThickness(2.f);
    menuPanel.setOutlineColor(sf::Color(210, 160, 60, 210));

    constexpr float durWidth = 96.f;
    constexpr float durHeight = 36.f;
    constexpr float durGap = 12.f;
    constexpr float durTotalWidth = durWidth * 3.f + durGap * 2.f;
    const float durY = panelY + 18.f;
    float durStartX = (windowSize.x - durTotalWidth) / 2.f;

    if (fontLoaded) {
        durationLabel.emplace(font, L"Время матча:", 20);
        durationLabel->setFillColor(sf::Color(245, 225, 185));
        durationLabel->setOutlineColor(sf::Color::Black);
        durationLabel->setOutlineThickness(1.5f);

        const sf::FloatRect labelBounds = durationLabel->getLocalBounds();
        durationLabel->setOrigin({
            labelBounds.position.x + labelBounds.size.x / 2.f,
            labelBounds.position.y + labelBounds.size.y / 2.f
        });

        const float rowWidth = labelBounds.size.x + 16.f + durTotalWidth;
        const float rowStartX = (windowSize.x - rowWidth) / 2.f;
        durationLabel->setPosition({rowStartX + labelBounds.size.x / 2.f, durY + durHeight / 2.f});
        durStartX = rowStartX + labelBounds.size.x + 16.f;
    }

    for (std::size_t i = 0; i < durationButtons.size(); ++i) {
        durationButtons[i].setSize({durWidth, durHeight});
        durationButtons[i].setPosition({durStartX + static_cast<float>(i) * (durWidth + durGap), durY});
        if (i == selectedDurationIndex) {
            durationButtons[i].setFillColor(sf::Color(135, 32, 32, 240));
            durationButtons[i].setOutlineColor(sf::Color(255, 215, 80));
            durationButtons[i].setOutlineThickness(3.f);
        } else {
            durationButtons[i].setFillColor(sf::Color(42, 22, 28, 220));
            durationButtons[i].setOutlineColor(sf::Color(165, 125, 95));
            durationButtons[i].setOutlineThickness(2.f);
        }
    }

    constexpr float playWidth = 220.f;
    constexpr float exitWidth = 180.f;
    constexpr float actionHeight = 48.f;
    constexpr float actionGap = 24.f;
    constexpr float actionTotalWidth = playWidth + exitWidth + actionGap;
    const float actionStartX = (windowSize.x - actionTotalWidth) / 2.f;
    const float actionY = panelY + 74.f;

    playButton.setSize({playWidth, actionHeight});
    playButton.setPosition({actionStartX, actionY});
    playButton.setFillColor(sf::Color(165, 38, 32, 245));
    playButton.setOutlineColor(sf::Color(255, 210, 80));
    playButton.setOutlineThickness(2.5f);

    exitButton.setSize({exitWidth, actionHeight});
    exitButton.setPosition({actionStartX + playWidth + actionGap, actionY});
    exitButton.setFillColor(sf::Color(55, 26, 32, 230));
    exitButton.setOutlineColor(sf::Color(195, 160, 140));
    exitButton.setOutlineThickness(2.f);

    if (fontLoaded) {
        if (!backgroundLoaded) {
            titleText.emplace(font, "GAME", 56);
            titleText->setFillColor(sf::Color::White);
            const sf::FloatRect titleBounds = titleText->getLocalBounds();
            titleText->setOrigin({
                titleBounds.position.x + titleBounds.size.x / 2.f,
                titleBounds.position.y + titleBounds.size.y / 2.f
            });
            titleText->setPosition({windowSize.x / 2.f, windowSize.y * 0.18f});
        }

        const std::array<const wchar_t*, 3> durationLabels = {L"3 мин", L"5 мин", L"10 мин"};
        for (std::size_t i = 0; i < durationTexts.size(); ++i) {
            durationTexts[i].emplace(font, durationLabels[i], 18);
            durationTexts[i]->setFillColor(sf::Color::White);
            durationTexts[i]->setOutlineColor(sf::Color::Black);
            durationTexts[i]->setOutlineThickness(1.5f);
            centerTextInRect(*durationTexts[i], durationButtons[i]);
        }

        playText.emplace(font, L"Играть", 24);
        playText->setFillColor(sf::Color::White);
        playText->setOutlineColor(sf::Color::Black);
        playText->setOutlineThickness(1.5f);
        centerTextInRect(*playText, playButton);

        exitText.emplace(font, L"Выход", 24);
        exitText->setFillColor(sf::Color::White);
        exitText->setOutlineColor(sf::Color::Black);
        exitText->setOutlineThickness(1.5f);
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

float MainMenu::getSelectedDuration() const {
    return durationOptions[selectedDurationIndex];
}

MenuAction MainMenu::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (const auto* mousePressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mousePressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f mousePos = window.mapPixelToCoords(mousePressed->position);

            for (std::size_t i = 0; i < durationButtons.size(); ++i) {
                if (durationButtons[i].getGlobalBounds().contains(mousePos)) {
                    selectedDurationIndex = i;
                    return MenuAction::None;
                }
            }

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

    for (std::size_t i = 0; i < durationButtons.size(); ++i) {
        const bool selected = (i == selectedDurationIndex);
        const bool hovered = durationButtons[i].getGlobalBounds().contains(mousePos);

        if (selected) {
            durationButtons[i].setFillColor(sf::Color(135, 32, 32, 240));
            durationButtons[i].setOutlineColor(sf::Color(255, 215, 80));
            durationButtons[i].setOutlineThickness(3.f);
        } else if (hovered) {
            durationButtons[i].setFillColor(sf::Color(85, 30, 36, 230));
            durationButtons[i].setOutlineColor(sf::Color(240, 220, 190));
            durationButtons[i].setOutlineThickness(2.f);
        } else {
            durationButtons[i].setFillColor(sf::Color(42, 22, 28, 220));
            durationButtons[i].setOutlineColor(sf::Color(165, 125, 95));
            durationButtons[i].setOutlineThickness(2.f);
        }
    }

    if (playButton.getGlobalBounds().contains(mousePos)) {
        playButton.setFillColor(sf::Color(205, 52, 40, 255));
        playButton.setOutlineColor(sf::Color(255, 235, 140));
        playButton.setOutlineThickness(3.f);
    } else {
        playButton.setFillColor(sf::Color(165, 38, 32, 245));
        playButton.setOutlineColor(sf::Color(255, 210, 80));
        playButton.setOutlineThickness(2.5f);
    }

    if (exitButton.getGlobalBounds().contains(mousePos)) {
        exitButton.setFillColor(sf::Color(95, 36, 44, 245));
        exitButton.setOutlineColor(sf::Color::White);
        exitButton.setOutlineThickness(2.f);
    } else {
        exitButton.setFillColor(sf::Color(55, 26, 32, 230));
        exitButton.setOutlineColor(sf::Color(195, 160, 140));
        exitButton.setOutlineThickness(2.f);
    }
}

void MainMenu::draw(sf::RenderWindow& window) const {
    if (backgroundSprite) {
        window.draw(*backgroundSprite);
    }
    window.draw(menuPanel);

    for (const sf::RectangleShape& btn : durationButtons) {
        window.draw(btn);
    }
    window.draw(playButton);
    window.draw(exitButton);

    if (!backgroundLoaded && titleText) {
        window.draw(*titleText);
    }
    if (durationLabel) {
        window.draw(*durationLabel);
    }
    for (const auto& text : durationTexts) {
        if (text) {
            window.draw(*text);
        }
    }
    if (playText) {
        window.draw(*playText);
    }
    if (exitText) {
        window.draw(*exitText);
    }
}
