#pragma once
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <vector>

class Sword {
public:
    Sword();

    void setLevel(int level);
    void setSpeedMult(float mult) { speedMult_ = mult; }
    void setSizeMult(float mult) { sizeMult_ = mult; }

    std::vector<std::size_t> update(
        float dt, const sf::FloatRect& playerBounds,
        bool facingRight, const std::vector<sf::FloatRect>& targets
    );


    void draw(sf::RenderWindow& window) const;

private:
    sf::Texture texture;
    sf::Sprite sprite;
    sf::RectangleShape hitbox;
    sf::Vector2f swingHitboxPosition{};
    
    int framewidth = 0;
    int frameheight = 0;
    
    float attackInterval = 1.f;
    float attackTimer = 0.f;
    float swingDuration = 0.27f;
    float swingTimer = 0.f;
    
    float sizeScale_ = 1.f;  // Растет с уровнем
    float speedMult_ = 1.f;
    float sizeMult_ = 1.f;
    
    bool swingFacingRight = true;
    std::vector<std::size_t> alreadyHit;
    bool textureLoaded = false;

};