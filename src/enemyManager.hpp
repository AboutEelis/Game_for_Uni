#pragma once

#include <cstddef>
#include <vector>
#include <SFML/Graphics.hpp>

class Player;

class Enemy {
public:
    Enemy();
    void update(float dt, const sf::Vector2f& targetPosition);
    void draw(sf::RenderWindow& window) const;
    bool isDead() const;

    void takeDamage(float amount);
    sf::FloatRect getBounds() const;
    sf::Vector2f getCenter() const;
    sf::Vector2f getVelocity() const;
    float getMass() const;
    void move(const sf::Vector2f& offset);
    void setPosition(sf::Vector2f position);
    void applyImpulse(const sf::Vector2f& impulse);

private:
    sf::RectangleShape shape;
    sf::Vector2f velocity{0.f, 0.f};
    float speed;
    float mass;
    float health;
    bool dead;
};

class EnemyManager {
public:
    explicit EnemyManager(int maxEnemies);
    void setPlayer(Player* player);
    void setWorldSize(sf::Vector2f worldSize);
    void spawnEnemy();
    void removeDead();
    void update(float dt);
    void draw(sf::RenderWindow& window);

    std::vector<sf::FloatRect> getBounds() const;
    void damageEnemy(std::size_t index, float amount);

private:
    void resolveCollisions(float dt);

    std::vector<Enemy> enemies;
    int maxEnemies;
    Player* player = nullptr;
    sf::Vector2f worldSize_{3200.f, 2400.f};
};