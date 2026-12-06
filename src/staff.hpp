#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <vector>

struct StaffHit {
    std::size_t targetIndex;
    float damage;
};

class Staff {
public:
    Staff();

    void setLevel(int level);
    void setSpeedMult(float mult) { speedMult_ = mult; }
    void setSizeMult(float mult) { sizeMult_ = mult; }
    void setProjectileSpeedMult(float mult) { projectileSpeedMult_ = mult; }

    std::vector<StaffHit> update(
        float dt,
        sf::Vector2f playerCenter,
        const std::vector<sf::FloatRect>& targets
    );

    void draw(sf::RenderWindow& window);

private:
    struct Projectile {
        sf::CircleShape shape;  // зона попадания (рисуется спрайт, а не она)
        sf::Vector2f velocity;
        float damage;
        float lifetime;

        Projectile(sf::Vector2f position, sf::Vector2f direction, float damage, float radius);
    };

    bool fireAtNearest(sf::Vector2f playerCenter, const std::vector<sf::FloatRect>& targets);
    int shotsPerVolley() const;

    sf::Texture texture_;
    sf::Sprite sprite_;
    bool textureLoaded_ = false;

    std::vector<Projectile> projectiles_;
    float attackTimer_ = 0.f;
    float attackInterval_ = 0.9f;
    float projectileSpeed_ = 270.f;

    float shotDelay_ = 0.12f;
    float shotTimer_ = 0.f;
    int shotsLeft_ = 0;

    int level_ = 1;
    float speedMult_ = 1.f;
    float sizeMult_ = 1.f;
    float projectileSpeedMult_ = 1.f;
};