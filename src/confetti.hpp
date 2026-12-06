#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <random>
#include <vector>

class Confetti {
public:
    void burst(sf::Vector2f windowSize);  // залп из двух нижних углов
    void update(float dt);
    void draw(sf::RenderWindow& window) const;

private:
    struct Piece {
        sf::RectangleShape shape;
        sf::Vector2f velocity{};
        sf::Color color;
        float lifetime = 0.f;
        float maxLifetime = 1.f;
        float rotation = 0.f;   // градусы
        float spin = 0.f;       // градусов в секунду
        float flipPhase = 0.f;  // имитация переворота в воздухе
        float flipSpeed = 0.f;
    };

    std::vector<Piece> pieces_;
    std::mt19937 random_{std::random_device{}()};
    static constexpr std::size_t maxPieces_ = 300;
};