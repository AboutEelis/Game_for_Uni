#include "dvdlogo.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {
constexpr float pi = 3.14159265f;
constexpr float baseWidth = 70.f;    // ширина логотипа на экране на 1 уровне
constexpr float baseSpeed = 170.f;   // пикселей в секунду
constexpr float hitInterval = 0.5f;  // как часто один и тот же враг получает урон
}

DvdLogo::DvdLogo() : sprite_(texture_) {
    if (!texture_.loadFromFile(std::string(ASSETS_DIR) + "dvd_logo.png")) {
        std::cerr << "Не удалось загрузить assets/dvd_logo.png\n";
    } else {
        textureLoaded_ = true;
        texture_.setSmooth(true);

        const sf::Vector2u textureSize = texture_.getSize();
        sprite_.setTextureRect(sf::IntRect(
            {0, 0},
            {static_cast<int>(textureSize.x), static_cast<int>(textureSize.y)}
        ));
        sprite_.setOrigin({textureSize.x / 2.f, textureSize.y / 2.f});
        aspect_ = static_cast<float>(textureSize.y) / static_cast<float>(textureSize.x);
    }

    fallback_.setFillColor(sf::Color(255, 0, 255, 200));
}

void DvdLogo::setLevel(int level) {
    level_ = std::clamp(level, 1, 8);
}

// 1 логотип, на 4 уровне 2, на 8 уровне 3
int DvdLogo::logoCount() const {
    return 1 + (level_ >= 4 ? 1 : 0) + (level_ >= 8 ? 1 : 0);
}

void DvdLogo::spawnLogo(sf::FloatRect viewBounds) {
    const float minX = viewBounds.position.x + size_.x;
    const float maxX = std::max(minX, viewBounds.position.x + viewBounds.size.x - size_.x);
    const float minY = viewBounds.position.y + size_.y;
    const float maxY = std::max(minY, viewBounds.position.y + viewBounds.size.y - size_.y);

    std::uniform_real_distribution<float> x(minX, maxX);
    std::uniform_real_distribution<float> y(minY, maxY);
    std::uniform_int_distribution<int> quarter(0, 3);
    std::uniform_real_distribution<float> jitter(-0.35f, 0.35f);

    // Диагональное движение, как у настоящего DVD-логотипа
    const float angle = pi / 4.f + static_cast<float>(quarter(random_)) * pi / 2.f + jitter(random_);

    Logo logo;
    logo.position = {x(random_), y(random_)};
    logo.direction = {std::cos(angle), std::sin(angle)};
    logos_.push_back(logo);
}

std::vector<StaffHit> DvdLogo::update(
    float dt,
    sf::FloatRect viewBounds,
    const std::vector<sf::FloatRect>& targets
) {
    const float levelBonus = static_cast<float>(level_ - 1);
    const float width = baseWidth * (1.f + 0.15f * levelBonus) * sizeMult_;
    size_ = {width, width * aspect_};

    const float speed = baseSpeed * (1.f + 0.10f * levelBonus) * projectileSpeedMult_;
    const float damage = 14.f + 4.f * levelBonus;

    while (static_cast<int>(logos_.size()) < logoCount())
        spawnLogo(viewBounds);

    hitCooldown_.resize(targets.size(), 0.f);
    for (float& cooldown : hitCooldown_)
        cooldown = std::max(0.f, cooldown - dt);

    const sf::Vector2f half = size_ / 2.f;
    const float left = viewBounds.position.x + half.x;
    const float right = std::max(left, viewBounds.position.x + viewBounds.size.x - half.x);
    const float top = viewBounds.position.y + half.y;
    const float bottom = std::max(top, viewBounds.position.y + viewBounds.size.y - half.y);
    std::vector<StaffHit> hits;

    for (Logo& logo : logos_) {
        logo.position += logo.direction * speed * dt;

        // Отскок от границ видимого экрана
        if (logo.position.x < left) {
            logo.position.x = left;
            logo.direction.x = std::abs(logo.direction.x);
        } else if (logo.position.x > right) {
            logo.position.x = right;
            logo.direction.x = -std::abs(logo.direction.x);
        }

        if (logo.position.y < top) {
            logo.position.y = top;
            logo.direction.y = std::abs(logo.direction.y);
        } else if (logo.position.y > bottom) {
            logo.position.y = bottom;
            logo.direction.y = -std::abs(logo.direction.y);
        }

        const sf::FloatRect bounds({logo.position.x - half.x, logo.position.y - half.y}, size_);

        for (std::size_t i = 0; i < targets.size(); ++i) {
            const sf::FloatRect& target = targets[i];

            if (target.size.x <= 0.f || target.size.y <= 0.f)
                continue;

            if (hitCooldown_[i] > 0.f)
                continue;

            if (bounds.findIntersection(target).has_value()) {
                hits.push_back({i, damage});
                hitCooldown_[i] = hitInterval / speedMult_;
            }
        }
    }

    return hits;
}

void DvdLogo::draw(sf::RenderWindow& window) {
    for (const Logo& logo : logos_) {
        if (textureLoaded_) {
            const sf::Vector2u textureSize = texture_.getSize();

            sprite_.setScale({
                size_.x / static_cast<float>(textureSize.x),
                size_.y / static_cast<float>(textureSize.y)
            });
            sprite_.setPosition(logo.position);
            window.draw(sprite_);
        } else {
            fallback_.setSize(size_);
            fallback_.setOrigin(size_ / 2.f);
            fallback_.setPosition(logo.position);
            window.draw(fallback_);
        }
    }
}