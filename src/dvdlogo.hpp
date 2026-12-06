#pragma once

#include <SFML/Graphics.hpp>
#include <random>
#include <vector>

#include "staff.hpp"  // здесь лежит StaffHit

class DvdLogo {
public:
    DvdLogo();

    void setLevel(int level);
    void setSpeedMult(float mult) { speedMult_ = mult; }  // как часто бьёт одного врага
    void setSizeMult(float mult) { sizeMult_ = mult; }
    void setProjectileSpeedMult(float mult) { projectileSpeedMult_ = mult; }

    std::vector<StaffHit> update(
        float dt,
        sf::FloatRect viewBounds,
        const std::vector<sf::FloatRect>& targets
    );

    void draw(sf::RenderWindow& window);

private:
    struct Logo {
        sf::Vector2f position;   // центр
        sf::Vector2f direction;  // единичный вектор
    };

    int logoCount() const;
    void spawnLogo(sf::FloatRect viewBounds);

    sf::Texture texture_;
    sf::Sprite sprite_;
    sf::RectangleShape fallback_;  // запасной прямоугольник, если нет картинки
    bool textureLoaded_ = false;

    std::vector<Logo> logos_;
    std::vector<float> hitCooldown_;  // по номеру врага
    std::mt19937 random_{std::random_device{}()};

    float aspect_ = 117.f / 250.f;    // высота / ширина картинки
    sf::Vector2f size_{70.f, 33.f};   // размер на экране, пересчитывается в update
    int level_ = 1;
    float speedMult_ = 1.f;
    float sizeMult_ = 1.f;
    float projectileSpeedMult_ = 1.f;
};