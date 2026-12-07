#include "player.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <cstdint>

Player::Player() : sprite(texture), speed(200.f), health(100.f) {
    if (!texture.loadFromFile(std::string(ASSETS_DIR) + "player_walk.png")) {
        std::cerr << "Не удалось загрузить assets/player_walk.png\n";
    }

    healthBarBackground.setSize({40.f, 5.f});
    healthBarBackground.setFillColor(sf::Color(50,50,50));

    healthBarFill.setSize({40.f, 5.f});
    healthBarFill.setFillColor(sf::Color::Red);

    sprite.setTextureRect(sf::IntRect({0,0}, {frameWidth, frameHeight}));
    sprite.setOrigin({frameWidth/2.f, frameHeight/2.f});
    sprite.setPosition({200.f, 300.f});
    sprite.setScale({kSpriteScale, kSpriteScale});

}

void Player::setCenter(sf::Vector2f position) {
    sprite.setPosition(position);
}

void Player::takeDamage(float amount) {
    health = std::clamp(health - amount, 0.f, maxHealth);

    if (amount > 0.f)
        hitFlashTimer = hitFlashDuration;
}

bool Player::isDead() const {
    return health <= 0.f;
}

void Player::startDeath() {
    dying = true;
    deathTimer = 0.f;

    // Запоминаем «пол»: нижний край спрайта в момент смерти
    const sf::FloatRect bounds = sprite.getGlobalBounds();
    deathBottomY = bounds.position.y + bounds.size.y;

    sprite.setColor(sf::Color(255, 60, 60));
}

bool Player::updateDeathAnimation(float dt) {
    deathTimer = std::min(deathTimer + dt, deathDuration);

    const float t = deathTimer / deathDuration;        // от 0 до 1
    const float eased = 1.f - (1.f - t) * (1.f - t);   // быстро в начале, плавно в конце

    const float scaleY = kSpriteScale * (1.f - 0.85f * eased); // сплющивается до 15% высоты
    const float scaleX = kSpriteScale * (1.f + 0.6f * eased);  // и расплывается вширь

    sprite.setScale({facingRight ? scaleX : -scaleX, scaleY});

    // Точка привязки в центре, поэтому опускаем спрайт, чтобы низ остался на месте
    sprite.setPosition({sprite.getPosition().x, deathBottomY - frameHeight * scaleY / 2.f});

    return deathTimer >= deathDuration;
}

void Player::heal(float amount) {
    health = std::clamp(health + amount, 0.f, maxHealth);
}

void Player::setSpeedMult(float mult) {
    speed = 200.f * mult;
}

void Player::setMaxHealth(float value) {
    if (value > maxHealth) {
        health += value - maxHealth;
        maxHealth = value;
    }
}

bool Player::isFacingRight() const {
    return facingRight;
}

sf::FloatRect Player::getBounds() const {
    return sprite.getGlobalBounds();
}

sf::Vector2f Player::getPosition() const {
    return sprite.getPosition();
}

void Player::setPosition(sf::Vector2f position) {
    sprite.setPosition(position);
}

void Player::update(float dt, sf::Vector2f windowSize) {
    bool moving = false;

    bool up    = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::Up);
    bool down  = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::Down);
    bool left  = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::Left);
    bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::Right);
    // Движение
    if (up){
        sprite.move({0.f, -speed * dt});
        moving = true;
    }
    if (down){
        sprite.move({0.f, speed * dt});
        moving = true;
    }
    if (left){
        sprite.move({-speed * dt, 0.f});
        moving = true;
        facingRight = false;
    }
    if (right){
        sprite.move({speed * dt, 0.f});
        moving = true;
        facingRight = true;
    }

    if (moving) {
        animTimer += dt;
        while (animTimer >= frameTime) {
            animTimer -= frameTime;
            currentFrame = (currentFrame + 1) % frameCount;
        }
    } else {
        animTimer = 0.f;
        currentFrame = 0;
    }

    sprite.setTextureRect(sf::IntRect({currentFrame * frameWidth, 0}, {frameWidth, frameHeight}));
    sprite.setScale({facingRight ? kSpriteScale : -kSpriteScale, kSpriteScale});
    

    // Не выходить за границы окна
    sf::Vector2f pos = sprite.getPosition();
    sf::Vector2f half = sprite.getGlobalBounds().size / 2.f;
    pos.x = std::clamp(pos.x, half.x, windowSize.x - half.x);
    pos.y = std::clamp(pos.y, half.y, windowSize.y - half.y);
    sprite.setPosition(pos);

    // Покраснение после удара
    if (hitFlashTimer > 0.f)
        hitFlashTimer = std::max(0.f, hitFlashTimer - dt);

    const float flash = hitFlashTimer / hitFlashDuration;  // от 1 до 0
    const auto tone = static_cast<std::uint8_t>(255.f * (1.f - 0.75f * flash));
    sprite.setColor(sf::Color(255, tone, tone));
}

void Player::draw(sf::RenderWindow& window) {
    window.draw(sprite);

    if (dying)
        return;
        
    const sf::FloatRect bounds = sprite.getGlobalBounds();
    constexpr float barWidth = 40.f;
    constexpr float barHeight = 5.f;
    constexpr float barOffset = 4.f;

    const float x = bounds.position.x + (bounds.size.x - barWidth) / 2.f;
    const float y = bounds.position.y + (bounds.size.y + barOffset);

    const float healthRatio = std::clamp(health / maxHealth, 0.f, 1.f);

    healthBarBackground.setPosition({x,y});
    healthBarFill.setPosition({x,y});
    healthBarFill.setSize({barWidth * healthRatio, barHeight});

    window.draw(healthBarBackground);
    window.draw(healthBarFill);
}

