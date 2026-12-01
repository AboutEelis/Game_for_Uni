#pragma once

#include <SFML/Graphics.hpp>

#include "player.hpp"
#include "enemyManager.hpp"
#include "progression.hpp"
#include "staff.hpp"
#include "sword.hpp"
#include "aura.hpp"

class Game {
public:
    Game();

    void handleEvent(const sf::Event& event);
    void update(float dt, sf::Vector2f windowSize);
    void draw(sf::RenderWindow& window);

private:
    enum class State { Playing, ChoosingUpgrade };

    void drawHud(sf::RenderWindow& window);
    void drawUpgradeMenu(sf::RenderWindow& window);
    std::string describe(UpgradeId id) const;

    Player player_;
    Progression progression_;
    Sword sword_;
    Staff staff_;
    Aura aura_;
    EnemyManager enemies_{5};

    State state_ = State::Playing;
    std::vector<UpgradeId> choices_;

    sf::Font font_;
    bool fontLoaded_ = false;

    float damageCooldown_ = 0.f;
    static constexpr float damageInterval_ = 0.05f;
    static constexpr float damageAmount_ = 1.5f;
    static constexpr int xpPerKill_ = 4;
};