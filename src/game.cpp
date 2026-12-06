#include "game.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

Game::Game() {
    player_.setPosition(worldSize_ / 2.f);
    enemies_.setWorldSize(worldSize_);
    enemies_.setPlayer(&player_);
    buildMapVisuals();
    updateCamera({800.f, 600.f});
}

void Game::buildMapVisuals() {
    constexpr float tileSize = 80.f;
    constexpr int cols = 40;
    constexpr int rows = 30;

    mapTiles_.setPrimitiveType(sf::PrimitiveType::Triangles);
    mapTiles_.resize(static_cast<std::size_t>(cols * rows * 6));

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const float x0 = static_cast<float>(col) * tileSize;
            const float y0 = static_cast<float>(row) * tileSize;
            const float x1 = x0 + tileSize;
            const float y1 = y0 + tileSize;

            const sf::Color color = ((row + col) % 2 == 0)
                ? sf::Color(102, 148, 74)
                : sf::Color(94, 138, 68);

            const std::size_t idx = static_cast<std::size_t>((row * cols + col) * 6);
            mapTiles_[idx + 0] = sf::Vertex{{x0, y0}, color};
            mapTiles_[idx + 1] = sf::Vertex{{x1, y0}, color};
            mapTiles_[idx + 2] = sf::Vertex{{x1, y1}, color};
            mapTiles_[idx + 3] = sf::Vertex{{x0, y0}, color};
            mapTiles_[idx + 4] = sf::Vertex{{x1, y1}, color};
            mapTiles_[idx + 5] = sf::Vertex{{x0, y1}, color};
        }
    }

    mapBorder_.setSize(worldSize_);
    mapBorder_.setPosition({0.f, 0.f});
    mapBorder_.setFillColor(sf::Color::Transparent);
    mapBorder_.setOutlineThickness(-8.f);
    mapBorder_.setOutlineColor(sf::Color(48, 72, 36));
}

void Game::updateCamera(sf::Vector2f viewSize) {
    camera_.setSize(viewSize);

    const sf::Vector2f halfView = viewSize / 2.f;
    const sf::Vector2f playerPos = player_.getPosition();
    const float camX = (viewSize.x >= worldSize_.x)
        ? worldSize_.x / 2.f
        : std::clamp(playerPos.x, halfView.x, worldSize_.x - halfView.x);
    const float camY = (viewSize.y >= worldSize_.y)
        ? worldSize_.y / 2.f
        : std::clamp(playerPos.y, halfView.y, worldSize_.y - halfView.y);

    camera_.setCenter({camX, camY});
}

void Game::update(float dt, sf::Vector2f windowSize) {
    player_.update(dt, worldSize_);
    updateCamera(windowSize);

    enemies_.update(dt);

    const sf::FloatRect playerBounds = player_.getBounds();
    const sf::Vector2f playerCenter{
            playerBounds.position.x + playerBounds.size.x / 2.f,
            playerBounds.position.y + playerBounds.size.y / 2.f
    };

    // Список целей для оружия.
    // Индекс в списке = номер врага.
    const std::vector<sf::FloatRect> targets = enemies_.getBounds();

    // Меч
    for (std::size_t index : sword_.update(dt, playerBounds, player_.isFacingRight(), targets))
        enemies_.damageEnemy(index, 12.f);

    // Посох работает после того, как его выбрали в прокачке.(1 пока заглушка)
    const int staffLevel = 1;

    if (staffLevel > 0) {
        staff_.setLevel(staffLevel);

        for (const StaffHit& hit : staff_.update(dt, playerCenter, targets)) {
                enemies_.damageEnemy(hit.targetIndex, hit.damage);
        }
    }

    // Аура
    const int auraLevel = 1;

    if (auraLevel > 0) {
        aura_.setLevel(auraLevel);

        for (const StaffHit& hit : aura_.update(dt, playerCenter, targets)) {
                enemies_.damageEnemy(hit.targetIndex, hit.damage);
        }
    }

    if (damageCooldown_ > 0.f)
        damageCooldown_ -= dt;

    bool touching = false;
    for (const sf::FloatRect& target : targets) {
        if (target.size.x > 0.f && target.size.y > 0.f &&
        playerBounds.findIntersection(target).has_value()) {
            touching = true;
            break;
        }
    }

    if (touching && damageCooldown_ <= 0.f) {
        player_.takeDamage(damageAmount_);
        damageCooldown_ = damageInterval_;
    } else if (!touching) {
        damageCooldown_ = 0.f;
    }
}

void Game::draw(sf::RenderWindow& window) {
    const sf::View previousView = window.getView();
    window.setView(camera_);

    window.draw(mapTiles_);
    window.draw(mapBorder_);
    aura_.draw(window);
    enemies_.draw(window);
    staff_.draw(window);
    sword_.draw(window);
    player_.draw(window);

    window.setView(previousView);
}