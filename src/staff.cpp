#include "staff.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

namespace {
// Ядро снаряда на картинке 512x512 и его центр (измерено по прозрачности)
constexpr float textureCoreDiameter = 126.f;
constexpr float textureCenterX = 254.f;
constexpr float textureCenterY = 266.f;

// Диаметр ядра на экране на нулевом размере (в пикселях)
constexpr float baseCoreDiameter = 22.f;
}

Staff::Projectile::Projectile(
    sf::Vector2f position,
    sf::Vector2f direction,
    float projectileDamage,
    float radius
)
    : shape(radius),
    velocity(direction),
    damage(projectileDamage),
    lifetime(3.f) {
        shape.setOrigin({radius, radius});
        shape.setPosition(position);
        shape.setFillColor(sf::Color(180, 90, 255));
}

Staff::Staff() : sprite_(texture_) {
    if (!texture_.loadFromFile(std::string(ASSETS_DIR) + "staff_projectile.png")) {
        std::cerr << "Не удалось загрузить assets/staff_projectile.png\n";
        return;
    }

    textureLoaded_ = true;
    texture_.setSmooth(true);  // сглаживание, картинка сильно уменьшается
    sprite_.setTexture(texture_, true);  // обновить область спрайта после загрузки
    sprite_.setOrigin({textureCenterX, textureCenterY});
}

void Staff::setLevel(int level) {
    level_ = std::clamp(level, 1, 8);
}

int Staff::shotsPerVolley() const {
    return 1 + (level_ >= 4 ? 1 : 0) + (level_ >= 8 ? 1 : 0);
}

bool Staff::fireAtNearest(
    sf::Vector2f playerCenter,
    const std::vector<sf::FloatRect>& targets
) {
    std::size_t nearestIndex = targets.size();
    float nearestDistanceSquared = std::numeric_limits<float>::max();
    sf::Vector2f nearestDelta{};

    for (std::size_t i = 0; i < targets.size(); ++i) {
        const sf::FloatRect& target = targets[i];

        if (target.size.x <= 0.f || target.size.y <= 0.f)
            continue;

        const float dx = target.position.x + target.size.x / 2.f - playerCenter.x;
        const float dy = target.position.y + target.size.y / 2.f - playerCenter.y;
        const float distanceSquared = dx * dx + dy * dy;

        if (distanceSquared < nearestDistanceSquared) {
            nearestDistanceSquared = distanceSquared;
            nearestIndex = i;
            nearestDelta = {dx, dy};
        }
    }

    if (nearestIndex == targets.size())
        return false;

    const float distance = std::sqrt(nearestDistanceSquared);
    if (distance <= 0.f)
        return false;

    const sf::Vector2f direction{nearestDelta.x / distance, nearestDelta.y / distance};
    const float damage = 10.f + 4.f * static_cast<float>(level_ - 1);
    const float radius = baseCoreDiameter * sizeMult_ / 2.f;

    projectiles_.emplace_back(playerCenter, direction, damage, radius);
    return true;
}

std::vector<StaffHit> Staff::update(
    float dt,
    sf::Vector2f playerCenter,
    const std::vector<sf::FloatRect>& targets
) {
    const float interval = attackInterval_ / speedMult_;
    attackTimer_ = std::min(attackTimer_ + dt, interval);

    if (shotsLeft_ == 0 && attackTimer_ >= interval) {
        // Новый залп: первый снаряд сразу
        if (fireAtNearest(playerCenter, targets)) {
            attackTimer_ = 0.f;
            shotsLeft_ = shotsPerVolley() - 1;
            shotTimer_ = shotDelay_ / speedMult_;
        }
    } else if (shotsLeft_ > 0) {
        // Остальные снаряды залпа с паузой
        shotTimer_ -= dt;

        if (shotTimer_ <= 0.f) {
            if (fireAtNearest(playerCenter, targets)) {
                --shotsLeft_;
                shotTimer_ = shotDelay_ / speedMult_;
            } else {
                shotsLeft_ = 0;  // целей не осталось, залп отменяется
            }
        }
    }

    std::vector<StaffHit> hits;
    std::vector<bool> targetAlreadyHit(targets.size(), false);

    for (std::size_t i = 0; i < projectiles_.size();) {
        Projectile& projectile = projectiles_[i];
        projectile.shape.move(
            projectile.velocity * projectileSpeed_ * projectileSpeedMult_ * dt
        );
        projectile.lifetime -= dt;

        std::size_t hitIndex = targets.size();
        float closestHitDistanceSquared = std::numeric_limits<float>::max();

        for (std::size_t j = 0; j < targets.size(); ++j) {
            if (targetAlreadyHit[j])
                continue;

            const sf::FloatRect& target = targets[j];

            if (target.size.x <= 0.f || target.size.y <= 0.f)
                continue;

            if (!projectile.shape.getGlobalBounds()
                     .findIntersection(target)
                     .has_value()) {
                continue;
            }

            const sf::Vector2f targetCenter{
                target.position.x + target.size.x / 2.f,
                target.position.y + target.size.y / 2.f
            };

            const sf::Vector2f projectileCenter = projectile.shape.getPosition();
            const float dx = targetCenter.x - projectileCenter.x;
            const float dy = targetCenter.y - projectileCenter.y;
            const float distanceSquared = dx * dx + dy * dy;

            if (distanceSquared < closestHitDistanceSquared) {
                closestHitDistanceSquared = distanceSquared;
                hitIndex = j;
            }
        }

        if (hitIndex != targets.size()) {
            hits.push_back({hitIndex, projectile.damage});
            targetAlreadyHit[hitIndex] = true;
            projectiles_.erase(projectiles_.begin() + static_cast<std::ptrdiff_t>(i));
        } else if (projectile.lifetime <= 0.f) {
            projectiles_.erase(projectiles_.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }

    return hits;
}

void Staff::draw(sf::RenderWindow& window) {
    for (const Projectile& projectile : projectiles_) {
        if (textureLoaded_) {
            const float diameter = projectile.shape.getRadius() * 2.f;
            const float scale = diameter / textureCoreDiameter;

            sprite_.setScale({scale, scale});
            sprite_.setPosition(projectile.shape.getPosition());
            window.draw(sprite_);
        } else {
            window.draw(projectile.shape);  // запасной вариант без картинки
        }
    }
}