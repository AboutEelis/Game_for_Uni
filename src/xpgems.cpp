#include "xpgems.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace {
constexpr float pi = 3.14159265f;

constexpr float gemSize = 28.f;           // размер камня на экране
constexpr float pickupRadius = 36.f;      // расстояние до центра игрока, с которого камень подбирается
constexpr float lifetime = 40.f;          // через сколько секунд камень исчезает
constexpr float blinkTime = 3.f;          // мигает перед исчезновением
constexpr float pullStart = 180.f;        // начальная скорость притяжения (пикс/с)
constexpr float pullAcceleration = 900.f; // как быстро она растёт
constexpr float maxPullSpeed = 800.f;
constexpr float popDrag = 5.f;            // торможение разлёта
}

XpGems::XpGems() : sprite_(texture_) {
    if (!texture_.loadFromFile(std::string(ASSETS_DIR) + "xp_gem.png")) {
        std::cerr << "Не удалось загрузить assets/xp_gem.png\n";
    } else {
        textureLoaded_ = true;
        texture_.setSmooth(true);

        const sf::Vector2u textureSize = texture_.getSize();

        // Спрайт создан, пока текстура была пустой: область показа задаём после загрузки
        sprite_.setTextureRect(sf::IntRect(
            {0, 0},
            {static_cast<int>(textureSize.x), static_cast<int>(textureSize.y)}
        ));
        sprite_.setOrigin({textureSize.x / 2.f, textureSize.y / 2.f});

        const float scale = gemSize / static_cast<float>(textureSize.x);
        sprite_.setScale({scale, scale});
    }

    // Запасной вариант без картинки: зелёный ромб
    const float radius = gemSize / 2.f;
    fallback_.setRadius(radius);
    fallback_.setPointCount(4);
    fallback_.setOrigin({radius, radius});
    fallback_.setFillColor(sf::Color(80, 230, 140));
}

void XpGems::spawn(sf::Vector2f position, int value) {
    // Слишком много камней: самый старый пропадает
    if (gems_.size() >= maxGems_)
        gems_.erase(gems_.begin());

    std::uniform_real_distribution<float> angle(0.f, 2.f * pi);
    std::uniform_real_distribution<float> speed(40.f, 110.f);
    std::uniform_real_distribution<float> phase(0.f, 2.f * pi);

    const float a = angle(random_);
    const float s = speed(random_);

    Gem gem;
    gem.position = position;
    gem.velocity = {std::cos(a) * s, std::sin(a) * s};
    gem.value = value;
    gem.bobPhase = phase(random_);

    gems_.push_back(gem);
}

int XpGems::update(float dt, sf::Vector2f playerCenter, sf::Vector2f windowSize) {
    int collected = 0;

    for (std::size_t i = 0; i < gems_.size();) {
        Gem& gem = gems_[i];
        gem.age += dt;

        if (gem.age >= lifetime) {
            gems_.erase(gems_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }

        const sf::Vector2f toPlayer = playerCenter - gem.position;
        const float distance = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);

        // Подбор
        if (distance <= pickupRadius) {
            collected += gem.value;
            gems_.erase(gems_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }

        // Магнит: попал в радиус, дальше летит к игроку, даже если тот отбежал
        if (!gem.attracted && distance <= magnetRadius_) {
            gem.attracted = true;
            gem.pullSpeed = pullStart;
        }

        if (gem.attracted) {
            gem.pullSpeed = std::min(gem.pullSpeed + pullAcceleration * dt, maxPullSpeed);
            gem.position += toPlayer / distance * gem.pullSpeed * dt;
        } else {
            // Разлёт при появлении быстро затухает
            gem.position += gem.velocity * dt;
            gem.velocity -= gem.velocity * (popDrag * dt);
        }

        // Не даём камню вылететь за окно
        gem.position.x = std::clamp(gem.position.x, 10.f, windowSize.x - 10.f);
        gem.position.y = std::clamp(gem.position.y, 10.f, windowSize.y - 10.f);

        ++i;
    }

    return collected;
}

void XpGems::draw(sf::RenderWindow& window) {
    for (const Gem& gem : gems_) {
        // Перед исчезновением камень мигает
        const float remaining = lifetime - gem.age;
        if (remaining < blinkTime && static_cast<int>(remaining * 8.f) % 2 == 0)
            continue;

        // Лёгкое покачивание вверх-вниз
        const float bob = std::sin(gem.age * 4.f + gem.bobPhase) * 3.f;
        const sf::Vector2f position{gem.position.x, gem.position.y + bob};

        if (textureLoaded_) {
            sprite_.setPosition(position);
            window.draw(sprite_);
        } else {
            fallback_.setPosition(position);
            window.draw(fallback_);
        }
    }
}