#pragma once
#include <SFML/Graphics.hpp>

class Player {
public:
    Player();
    void update(float dt, sf::Vector2f windowSize);
    void draw(sf::RenderWindow& window);
    void takeDamage(float amount);
    void heal(float amount);
    bool isFacingRight() const;
    void setSpeedMult(float mult);
    void setMaxHealth(float value);
    sf::FloatRect getBounds() const;
    sf::Vector2f getPosition() const;
    void setCenter(sf::Vector2f position);
    void setPosition(sf::Vector2f position);
    bool isDead() const;
    void startDeath();
    bool updateDeathAnimation(float dt);  // true, когда анимация закончилась

private:
    static constexpr float kSpriteScale = 0.28f;
    sf::Texture texture;
    sf::Sprite sprite;
    float speed;
    float health;

    float maxHealth = 100.f;
    sf::RectangleShape healthBarBackground;
    sf::RectangleShape healthBarFill;


    // Анимация ходьбы
    int currentFrame = 0; // Текущий кадр
    float animTimer = 0.f; // Сколько сек показывается текущий кадр
    float frameTime = 0.15f; // Сколько сек длится один кадр
    int frameCount = 4; // Сколько всего кадров
    int frameWidth = 174;
    int frameHeight = 198;

    // Разворот влево вправо
    bool facingRight = true;

    // Эффект урона
    float hitFlashTimer = 0.f;
    static constexpr float hitFlashDuration = 0.15f;

    // Смерть
    bool dying = false;
    float deathTimer = 0.f;
    float deathBottomY = 0.f;
    static constexpr float deathDuration = 0.6f;
};