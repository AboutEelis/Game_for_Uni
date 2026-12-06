#include "confetti.hpp"

#include <array>
#include <cmath>
#include <cstdint>

namespace {
constexpr float pi = 3.14159265f;
constexpr float gravity = 320.f;  // пикселей/с², вниз
constexpr float drag = 1.6f;      // сопротивление воздуха: из-за него конфетти парит
constexpr float fadeTime = 0.6f;  // за сколько секунд до конца пропадает

const std::array<sf::Color, 7> palette = {{
    sf::Color(255, 215, 0), sf::Color(255, 105, 180), sf::Color(0, 200, 255),
    sf::Color(120, 230, 90), sf::Color(255, 140, 0), sf::Color(170, 100, 255),
    sf::Color(255, 80, 80)
}};
}

void Confetti::burst(sf::Vector2f windowSize) {
    std::uniform_real_distribution<float> angle(40.f, 85.f);  // градусы над горизонтом
    std::uniform_real_distribution<float> speed(450.f, 900.f);
    std::uniform_real_distribution<float> width(6.f, 10.f);
    std::uniform_real_distribution<float> height(10.f, 16.f);
    std::uniform_real_distribution<float> life(2.4f, 3.4f);
    std::uniform_real_distribution<float> spin(-360.f, 360.f);
    std::uniform_real_distribution<float> flip(4.f, 10.f);
    std::uniform_real_distribution<float> startRotation(0.f, 360.f);
    std::uniform_real_distribution<float> startPhase(0.f, 2.f * pi);
    std::uniform_int_distribution<std::size_t> colorIndex(0, palette.size() - 1);

    for (int i = 0; i < 140; ++i) {
        if (pieces_.size() >= maxPieces_)
            return;

        // Чётные из левого угла, нечётные из правого
        const bool fromLeft = (i % 2 == 0);
        const float a = angle(random_) * pi / 180.f;
        const float s = speed(random_);

        Piece piece;
        piece.velocity = {std::cos(a) * s * (fromLeft ? 1.f : -1.f), -std::sin(a) * s};
        piece.color = palette[colorIndex(random_)];
        piece.maxLifetime = life(random_);
        piece.lifetime = piece.maxLifetime;
        piece.rotation = startRotation(random_);
        piece.spin = spin(random_);
        piece.flipPhase = startPhase(random_);
        piece.flipSpeed = flip(random_);

        const float w = width(random_);
        const float h = height(random_);
        piece.shape.setSize({w, h});
        piece.shape.setOrigin({w / 2.f, h / 2.f});
        piece.shape.setPosition({fromLeft ? 20.f : windowSize.x - 20.f, windowSize.y - 20.f});
        piece.shape.setFillColor(piece.color);

        pieces_.push_back(piece);
    }
}

void Confetti::update(float dt) {
    for (std::size_t i = 0; i < pieces_.size();) {
        Piece& piece = pieces_[i];
        piece.lifetime -= dt;

        if (piece.lifetime <= 0.f) {
            pieces_.erase(pieces_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }

        piece.velocity.y += gravity * dt;
        piece.velocity -= piece.velocity * (drag * dt);
        piece.shape.move(piece.velocity * dt);

        piece.rotation += piece.spin * dt;
        piece.flipPhase += piece.flipSpeed * dt;
        piece.shape.setRotation(sf::degrees(piece.rotation));
        piece.shape.setScale({std::cos(piece.flipPhase), 1.f});  // «переворот» в воздухе

        sf::Color color = piece.color;
        if (piece.lifetime < fadeTime)
            color.a = static_cast<std::uint8_t>(255.f * (piece.lifetime / fadeTime));
        piece.shape.setFillColor(color);

        ++i;
    }
}

void Confetti::draw(sf::RenderWindow& window) const {
    for (const Piece& piece : pieces_)
        window.draw(piece.shape);
}