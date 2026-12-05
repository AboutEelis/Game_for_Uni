#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "staff.hpp"  // здесь лежит StaffHit

class Orbit {
public:
    Orbit();

    void setLevel(int level);
    void setSpeedMult(float mult) { speedMult_ = mult; }  // как часто появляются волны
    void setSizeMult(float mult) { sizeMult_ = mult; }
    void setProjectileSpeedMult(float mult) { projectileSpeedMult_ = mult; }

    std::vector<StaffHit> update(
        float dt,
        sf::Vector2f playerCenter,
        const std::vector<sf::FloatRect>& targets
    );

    void draw(sf::RenderWindow& window);

private:
    int orbCount() const;

    sf::Texture texture_;
    sf::Sprite sprite_;
    sf::CircleShape fallback_;
    bool textureLoaded_ = false;

    std::vector<sf::Vector2f> orbPositions_;  // пересчитывается каждый кадр
    std::vector<float> hitCooldown_;          // по номеру врага

    bool active_ = false;       // сейчас шары на орбите
    float phaseTimer_ = 0.f;    // сколько осталось до смены фазы
    float angle_ = 0.f;
    float orbDiameter_ = 26.f;

    int level_ = 1;
    float speedMult_ = 1.f;
    float sizeMult_ = 1.f;
    float projectileSpeedMult_ = 1.f;
};