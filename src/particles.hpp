#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <random>
#include <vector>

class BloodParticles {
public:
    void spawnBurst(sf::Vector2f position, int count);
    void update(float dt);
    void draw(sf::RenderWindow& window) const;

private:
    struct Particle {
        sf::RectangleShape shape;
        sf::Vector2f velocity{};
        float lifetime = 0.f;
        float maxLifetime = 1.f;
        sf::Color color;
    };

    std::vector<Particle> particles_;
    std::mt19937 random_{std::random_device{}()};
    static constexpr std::size_t maxParticles_ = 400;
};