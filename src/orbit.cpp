#include "orbit.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {
constexpr float pi = 3.14159265f;

constexpr float activeDuration = 3.f;     // сколько секунд шары кружат
constexpr float orbitRadius = 110.f;      // расстояние от игрока до шаров
constexpr float hitInterval = 0.4f;       // как часто один враг получает урон
constexpr float baseOrbDiameter = 26.f;   // диаметр ядра шара на экране

// Размер ядра шара внутри картинки 512x512
constexpr float textureCoreDiameter = 128.f;
}

Orbit::Orbit() : sprite_(texture_) {
    if (!texture_.loadFromFile(std::string(ASSETS_DIR) + "orbit_projectile.png")) {
        std::cerr << "Не удалось загрузить assets/orbit_projectile.png\n";
    } else {
        textureLoaded_ = true;
        texture_.setSmooth(true);

        const sf::Vector2u textureSize = texture_.getSize();
        sprite_.setTextureRect(sf::IntRect(
            {0, 0},
            {static_cast<int>(textureSize.x), static_cast<int>(textureSize.y)}
        ));
        sprite_.setOrigin({textureSize.x / 2.f, textureSize.y / 2.f});
    }

    fallback_.setFillColor(sf::Color(80, 200, 255, 220));
}

void Orbit::setLevel(int level) {
    level_ = std::clamp(level, 1, 8);
}

// 1 шар, +1 на уровнях 2, 4, 6 и 8
int Orbit::orbCount() const {
    return 1 + (level_ >= 2 ? 1 : 0) + (level_ >= 4 ? 1 : 0)
             + (level_ >= 6 ? 1 : 0) + (level_ >= 8 ? 1 : 0);
}

std::vector<StaffHit> Orbit::update(
    float dt,
    sf::Vector2f playerCenter,
    const std::vector<sf::FloatRect>& targets
) {
    const float levelBonus = static_cast<float>(level_ - 1);
    const float damage = 8.f + 3.f * levelBonus;
    const float angularSpeed = 2.4f * (1.f + 0.12f * levelBonus) * projectileSpeedMult_;
    const float cooldown = std::max(0.8f, 3.f - 0.3f * levelBonus) / speedMult_;

    orbDiameter_ = baseOrbDiameter * sizeMult_;

    hitCooldown_.resize(targets.size(), 0.f);
    for (float& value : hitCooldown_)
        value = std::max(0.f, value - dt);

    // Чередуем фазы: шары на орбите / пауза до следующей волны
    phaseTimer_ -= dt;
    if (phaseTimer_ <= 0.f) {
        if (active_) {
            active_ = false;
            phaseTimer_ = cooldown;
        } else {
            active_ = true;
            phaseTimer_ = activeDuration;
        }
    }

    orbPositions_.clear();
    std::vector<StaffHit> hits;

    if (!active_)
        return hits;

    angle_ += angularSpeed * dt;

    const int count = orbCount();
    const float radius = orbDiameter_ / 2.f;

    for (int k = 0; k < count; ++k) {
        const float a = angle_ + static_cast<float>(k) * 2.f * pi / static_cast<float>(count);
        const sf::Vector2f position{
            playerCenter.x + std::cos(a) * orbitRadius,
            playerCenter.y + std::sin(a) * orbitRadius
        };
        orbPositions_.push_back(position);

        const sf::FloatRect bounds({position.x - radius, position.y - radius}, {orbDiameter_, orbDiameter_});

        for (std::size_t i = 0; i < targets.size(); ++i) {
            const sf::FloatRect& target = targets[i];

            if (target.size.x <= 0.f || target.size.y <= 0.f)
                continue;

            if (hitCooldown_[i] > 0.f)
                continue;

            if (bounds.findIntersection(target).has_value()) {
                hits.push_back({i, damage});
                hitCooldown_[i] = hitInterval;
            }
        }
    }

    return hits;
}

void Orbit::draw(sf::RenderWindow& window) {
    for (const sf::Vector2f& position : orbPositions_) {
        if (textureLoaded_) {
            const float scale = orbDiameter_ / textureCoreDiameter;

            sprite_.setScale({scale, scale});
            sprite_.setPosition(position);
            window.draw(sprite_);
        } else {
            const float radius = orbDiameter_ / 2.f;

            fallback_.setRadius(radius);
            fallback_.setOrigin({radius, radius});
            fallback_.setPosition(position);
            window.draw(fallback_);
        }
    }
}