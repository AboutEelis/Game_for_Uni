#include "aura.hpp"

#include <algorithm>
#include <iostream>
#include <string>

Aura::Aura() : sprite_(texture_) {
    if (!texture_.loadFromFile(std::string(ASSETS_DIR) + "aura.png")) {
        std::cerr << "Не удалось загрузить assets/aura.png\n";
    } else {
        textureLoaded_ = true;
        texture_.setSmooth(true);

        const sf::Vector2u textureSize = texture_.getSize();

        // Спрайт создан, пока текстура была пустой: область показа нужно задать после загрузки
        sprite_.setTextureRect(sf::IntRect(
            {0, 0},
            {static_cast<int>(textureSize.x), static_cast<int>(textureSize.y)}
        ));
        sprite_.setOrigin({textureSize.x / 2.f, textureSize.y / 2.f});

        // Если картинка слишком яркая и мешает, уменьшаем последнее число (0-255)
        sprite_.setColor(sf::Color(255, 255, 255, 122));
    }

    // Запасной вариант без картинки
    shape_.setPointCount(60);
    shape_.setFillColor(sf::Color(255, 220, 80, 60));
    shape_.setOutlineColor(sf::Color(255, 220, 80, 160));
    shape_.setOutlineThickness(2.f);
}

void Aura::setLevel(int level) {
    level_ = std::clamp(level, 1, 8);
}

std::vector<StaffHit> Aura::update(
    float dt,
    sf::Vector2f playerCenter,
    const std::vector<sf::FloatRect>& targets
) {
    started_ = true;
    const float levelBonus = static_cast<float>(level_ - 1);
    radius_ = (90.f + 8.f * levelBonus) * sizeMult_;
    const float damage = 6.f + 2.5f * levelBonus;

    // Картинка: диаметр на экране равен диаметру зоны урона
    if (textureLoaded_) {
        const float scale = radius_ * 2.f / static_cast<float>(texture_.getSize().x);
        sprite_.setScale({scale, scale});
        sprite_.setPosition(playerCenter);
    }

    shape_.setRadius(radius_);
    shape_.setOrigin({radius_, radius_});
    shape_.setPosition(playerCenter);

    std::vector<StaffHit> hits;

    const float interval = tickInterval_ / speedMult_;
    tickTimer_ += dt;
    while (tickTimer_ >= interval) {
        tickTimer_ -= interval;

        for (std::size_t i = 0; i < targets.size(); ++i) {
            const sf::FloatRect& target = targets[i];

            if (target.size.x <= 0.f || target.size.y <= 0.f)
                continue;

            const float dx = target.position.x + target.size.x / 2.f - playerCenter.x;
            const float dy = target.position.y + target.size.y / 2.f - playerCenter.y;

            if (dx * dx + dy * dy <= radius_ * radius_)
                hits.push_back({i, damage});
        }
    }

    return hits;
}

void Aura::draw(sf::RenderWindow& window) const {
    if (!started_)
        return;
    if (textureLoaded_)
        window.draw(sprite_);
    else
        window.draw(shape_);
}