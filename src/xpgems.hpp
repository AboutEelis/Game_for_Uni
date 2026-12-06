#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <random>
#include <vector>

class XpGems {
public:
    XpGems();

    void spawn(sf::Vector2f position, int value);

    // Двигает камни и подбирает те, до которых дотянулся игрок.
    // Возвращает собранный опыт.
    int update(float dt, sf::Vector2f playerCenter, sf::Vector2f windowSize);

    void draw(sf::RenderWindow& window);

    void setMagnetRadius(float radius) { magnetRadius_ = radius; }

private:
    struct Gem {
        sf::Vector2f position;
        sf::Vector2f velocity{};  // разлёт при появлении
        int value = 1;
        float age = 0.f;
        float bobPhase = 0.f;
        bool attracted = false;   // уже летит к игроку
        float pullSpeed = 0.f;    // скорость притяжения, растёт
    };

    sf::Texture texture_;
    sf::Sprite sprite_;
    sf::CircleShape fallback_;  // запасной ромб, если картинки нет
    bool textureLoaded_ = false;

    std::vector<Gem> gems_;
    std::mt19937 random_{std::random_device{}()};

    float magnetRadius_ = 120.f;  // с какого расстояния камни начинают лететь к игроку
    static constexpr std::size_t maxGems_ = 150;
};