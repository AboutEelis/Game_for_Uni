#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>

#include "player.hpp"
#include "particles.hpp"
#include "confetti.hpp"
#include "icons.hpp"
#include "xpgems.hpp"
#include "enemyManager.hpp"
#include "progression.hpp"
#include "staff.hpp"
#include "sword.hpp"
#include "aura.hpp"
#include "dvdlogo.hpp"
#include "orbit.hpp"

class Game {
public:
    explicit Game(sf::Vector2f windowSize);
    explicit Game(float matchDurationSeconds = 300.f);

    void handleEvent(const sf::Event& event);
    void update(float dt, sf::Vector2f windowSize);
    void draw(sf::RenderWindow& window);

    // Что хочет игрок после смерти (решает main)
    bool wantsRestart() const { return restartRequested_; }
    bool wantsQuit() const { return quitRequested_; }
    float remainingTime() const { return remainingTime_; }
    bool isVictory() const { return state_ == State::Victory; }
private:
    enum class State { Playing, Paused, ChoosingUpgrade, Dying, GameOver, Victory, FinalSession };

    void buildMapVisuals();
    void updateCamera(sf::Vector2f viewSize);
    void drawHud(sf::RenderWindow& window);
    void drawUpgradeMenu(sf::RenderWindow& window);
    void drawInventory(sf::RenderWindow& window);
    void drawGameOver(sf::RenderWindow& window);
    void drawPause(sf::RenderWindow& window);

    std::string describe(UpgradeId id, int nextLevel) const;
    std::size_t cardCount() const;
    sf::FloatRect cardRect(std::size_t index) const;
    sf::FloatRect buttonRect(std::size_t index) const;
    void chooseCard(std::size_t index);

    static constexpr sf::Vector2f worldSize_{3200.f, 2400.f};
    sf::View camera_;
    sf::VertexArray mapTiles_{sf::PrimitiveType::Triangles};
    sf::RectangleShape mapBorder_;

    Player player_;
    Progression progression_;
    Sword sword_;
    Staff staff_;
    Aura aura_;
    DvdLogo dvd_;
    Orbit orbit_;
    EnemyManager enemies_{15};
    BloodParticles blood_;
    Icons icons_;
    Confetti confetti_;
    XpGems gems_;

    State state_ = State::Playing;
    std::vector<UpgradeId> choices_;
    bool healOnly_ = false;
    bool finalSessionDefeat_ = false;

    bool restartRequested_ = false;
    bool quitRequested_ = false;

    // Статистика для экрана конца игры
    float matchDuration_ = 300.f;
    int totalKills_ = 0;
    float survivalTime_ = 0.f;
    float remainingTime_ = 300.f;

    sf::Vector2f windowSize_{1280.f, 720.f};

    sf::Font font_;
    bool fontLoaded_ = false;

    float damageCooldown_ = 0.f;
    static constexpr float damageInterval_ = 0.08f;
    static constexpr float damageAmount_ = 0.7f;
    static constexpr int bloodPerHit_ = 3;
    static constexpr int xpPerKill_ = 4;
    static constexpr float healAmount_ = 50.f;
};