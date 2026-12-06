#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "staff.hpp"

class Aura {
public:
    Aura();

    void setLevel(int level);
    void setSpeedMult(float mult) { speedMult_ = mult; }
    void setSizeMult(float mult) { sizeMult_ = mult; }

    std::vector<StaffHit> update(
        float dt,
        sf::Vector2f playerCenter,
        const std::vector<sf::FloatRect>& targets
    );

    void draw(sf::RenderWindow& window) const;

private:
    sf::Texture texture_;
    sf::Sprite sprite_;
    bool textureLoaded_ = false;
    bool started_ = false;

    sf::CircleShape shape_;  // запасной круг, если картинки нет
    float radius_ = 90.f;
    float tickTimer_ = 0.f;
    float tickInterval_ = 1.f;
    int level_ = 1;
    float speedMult_ = 1.f;
    float sizeMult_ = 1.f;
};