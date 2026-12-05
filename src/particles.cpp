#include "particles.hpp"

#include <cmath>
#include <cstdint>

namespace {
constexpr float pi = 3.14159265f;
constexpr float gravity = 450.f;  // пикселей/с², частицы падают вниз
}

void BloodParticles::spawnBurst(sf::Vector2f position, int count) {
    std::uniform_real_distribution<float> angle(0.f, 2.f * pi);
    std::uniform_real_distribution<float> speed(80.f, 240.f);
    std::uniform_real_distribution<float> size(3.f, 7.f);
    std::uniform_real_distribution<float> life(0.4f, 0.9f);
    std::uniform_int_distribution<int> red(130, 210);

    for (int i = 0; i < count; ++i) {
        if (particles_.size() >= maxParticles_)
            return;

        const float a = angle(random_);
        const float s = speed(random_);
        const float sz = size(random_);

        Particle particle;
        particle.velocity = {std::cos(a) * s, std::sin(a) * s - 60.f};  // чуть вверх
        particle.maxLifetime = life(random_);
        particle.lifetime = particle.maxLifetime;
        particle.color = sf::Color(static_cast<std::uint8_t>(red(random_)), 0, 10);

        particle.shape.setSize({sz, sz});
        particle.shape.setOrigin({sz / 2.f, sz / 2.f});
        particle.shape.setPosition(position);
        particle.shape.setFillColor(particle.color);

        particles_.push_back(particle);
    }
}

void BloodParticles::update(float dt) {
    for (std::size_t i = 0; i < particles_.size();) {
        Particle& particle = particles_[i];
        particle.lifetime -= dt;

        if (particle.lifetime <= 0.f) {
            particles_.erase(particles_.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }

        particle.velocity.y += gravity * dt;
        particle.shape.move(particle.velocity * dt);

        // Плавное исчезновение
        sf::Color color = particle.color;
        color.a = static_cast<std::uint8_t>(255.f * (particle.lifetime / particle.maxLifetime));
        particle.shape.setFillColor(color);

        ++i;
    }
}

void BloodParticles::draw(sf::RenderWindow& window) const {
    for (const Particle& particle : particles_)
        window.draw(particle.shape);
}