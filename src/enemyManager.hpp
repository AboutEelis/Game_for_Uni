#pragma once

#include <cstddef>
#include <vector>
#include <SFML/Graphics.hpp>

class Player;

enum class EnemyType {
    Chatgpt,
    Claude,
    Gemini,
    Deepseek,
    Cockroach,
    Dolg,
    Session
};

class Enemy {
public:
    explicit Enemy(EnemyType type = EnemyType::Chatgpt, bool enhanced = false);
    void update(float dt, const sf::Vector2f& targetPosition);
    void draw(sf::RenderWindow& window) const;
    bool isDead() const;

    void takeDamage(float amount, sf::Vector2f knockback = {});
    sf::FloatRect getBounds() const;
    sf::Vector2f getCenter() const;
    sf::Vector2f getVelocity() const;
    float getMass() const;
    EnemyType getType() const;
    float getRadius() const;
    void move(const sf::Vector2f& offset);
    void setPosition(sf::Vector2f position);
    void applyImpulse(const sf::Vector2f& impulse);

private:
    sf::RectangleShape shape;
    sf::Sprite sprite_; 
    sf::Vector2f baseSpriteScale{};
    float animationTime = 0.f;
    float animationPhase = 0.f;
    float hitFlashTimer = 0.f;
    EnemyType type;
    bool enhanced;
    sf::Vector2f velocity{0.f, 0.f};
    float speed;
    float mass;
    float collisionRadius;
    float health;
    bool dead;
};

class EnemyManager {
public:
    explicit EnemyManager(int maxEnemies);
    void setPlayer(Player* player);
    void setWorldSize(sf::Vector2f worldSize);
    void setMaxEnemies(int count);
    void setElapsedTime(float seconds);
    void spawnEnemy();
    void removeDead();
    void clear();
    void spawnSession(sf::Vector2f position);
    bool sessionTouches(const sf::FloatRect& bounds) const;
    void update(float dt);
    void draw(sf::RenderWindow& window);

    std::vector<sf::FloatRect> getBounds() const;
    bool damageEnemy(std::size_t index, float amount);
    int countKills();

private:
    void resolveCollisions(float dt);

    std::vector<Enemy> enemies;
    int maxEnemies;
    Player* player = nullptr;
    sf::Vector2f worldSize_{3200.f, 2400.f};
    float elapsedTime_ = 0.f;
    int kills = 0;
};
