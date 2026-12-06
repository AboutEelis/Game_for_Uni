#pragma once

#include <SFML/Graphics.hpp>

#include "player.hpp"
#include "enemyManager.hpp"
#include "progression.hpp"
#include "staff.hpp"
#include "sword.hpp"
#include "aura.hpp"

class Game {
public:
    Game();

    void update(float dt, sf::Vector2f windowSize);
    void draw(sf::RenderWindow& window);

private:
    void buildMapVisuals();
    void updateCamera(sf::Vector2f viewSize);

    static constexpr sf::Vector2f worldSize_{3200.f, 2400.f};
    sf::View camera_;
    sf::VertexArray mapTiles_{sf::PrimitiveType::Triangles};
    sf::RectangleShape mapBorder_;

    Player player_;
    Progression progression_;
    Sword sword_;
    Staff staff_;
    Aura aura_;
    EnemyManager enemies_{15};

    float damageCooldown_ = 0.f;
    static constexpr float damageInterval_ = 0.05f;
    static constexpr float damageAmount_ = 1.5f;
};