#include "game.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

namespace {

sf::String utf8(const std::string& text) {
    return sf::String::fromUtf8(text.begin(), text.end());
}
}

Game::Game() {
    enemies_.setPlayer(&player_);

    fontLoaded_ = font_.openFromFile(std::string(ASSETS_DIR) + "font.ttf");
    if (!fontLoaded_)
        std::cerr << "Не удалось загрузить assets/font.ttf\n";
}

void Game::handleEvent(const sf::Event& event) {
    if (state_ != State::ChoosingUpgrade)
        return;

    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (key == nullptr)
        return;

    int index = -1;
    if (key->scancode == sf::Keyboard::Scan::Num1 || key->scancode == sf::Keyboard::Scan::Numpad1)
        index = 0;
    else if (key->scancode == sf::Keyboard::Scan::Num2 || key->scancode == sf::Keyboard::Scan::Numpad2)
        index = 1;
    else if (key->scancode == sf::Keyboard::Scan::Num3 || key->scancode == sf::Keyboard::Scan::Numpad3)
        index = 2;

    if (index < 0 || index >= static_cast<int>(choices_.size()))
        return;

    if (progression_.choose(choices_[static_cast<std::size_t>(index)])) {
        choices_.clear();
        state_ = State::Playing;
    }
}

void Game::update(float dt, sf::Vector2f windowSize) {
    if (state_ == State::ChoosingUpgrade)
        return;

    if (progression_.hasPendingChoice()) {
        choices_ = progression_.makeChoices();

        if (!choices_.empty()) {
            state_ = State::ChoosingUpgrade;
            return;
        }
    }

    const int swordLevel = progression_.itemLevel(UpgradeId::Sword);
    const int staffLevel = progression_.itemLevel(UpgradeId::Staff);
    const int auraLevel = progression_.itemLevel(UpgradeId::Aura);

    const float moveSpeed = 1.f + 0.10f * static_cast<float>(progression_.itemLevel(UpgradeId::SpeedTome));
    const float attackSpeed = 1.f + 0.10f * static_cast<float>(progression_.itemLevel(UpgradeId::AttackSpeedTome));

    player_.setSpeedMult(moveSpeed);
    player_.setMaxHealth(100.f + 20.f * static_cast<float>(progression_.itemLevel(UpgradeId::HealthTome)));
    sword_.setSpeedMult(attackSpeed);
    staff_.setSpeedMult(attackSpeed);
    aura_.setSpeedMult(attackSpeed);

    player_.update(dt, windowSize);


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
    const float swordDamage = 12.f + 4.f * static_cast<float>(swordLevel - 1);
    for (std::size_t index : sword_.update(dt, playerBounds, player_.isFacingRight(), targets))
        enemies_.damageEnemy(index, swordDamage);

    // Посох работает после того, как его выбрали в прокачке.
    if (staffLevel > 0) {
        staff_.setLevel(staffLevel);

        for (const StaffHit& hit : staff_.update(dt, playerCenter, targets))
            enemies_.damageEnemy(hit.targetIndex, hit.damage);
    }

    // Аура тоже
    if (auraLevel > 0) {
        aura_.setLevel(auraLevel);

        for (const StaffHit& hit : aura_.update(dt, playerCenter, targets)) {
                enemies_.damageEnemy(hit.targetIndex, hit.damage);
        }
    }

    const int kills = enemies_.countKills();
    if (kills > 0)
        progression_.gainXp(kills * xpPerKill_);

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
    aura_.draw(window);
    enemies_.draw(window);
    staff_.draw(window);
    sword_.draw(window);
    player_.draw(window);

    drawHud(window);

    if (state_ == State::ChoosingUpgrade)
        drawUpgradeMenu(window);
}

void Game::drawHud(sf::RenderWindow& window) {
    const float width = static_cast<float>(window.getSize().x);
    const float ratio = std::clamp(
        static_cast<float>(progression_.xp()) / static_cast<float>(progression_.xpRequired()),
        0.f, 1.f
    );

    sf::RectangleShape back({width, 14.f});
    back.setFillColor(sf::Color(30, 30, 30, 220));
    window.draw(back);

    sf::RectangleShape fill({width * ratio, 14.f});
    fill.setFillColor(sf::Color(80, 170, 255));
    window.draw(fill);

    if (fontLoaded_) {
        sf::Text level(font_, utf8("Уровень " + std::to_string(progression_.playerLevel())), 18);
        level.setOutlineColor(sf::Color::Black);
        level.setOutlineThickness(2.f);
        level.setPosition({8.f, 16.f});
        window.draw(level);
    }
}

void Game::drawUpgradeMenu(sf::RenderWindow& window) {
    if (!fontLoaded_)
        return;

    const sf::Vector2f size(window.getSize());

    sf::RectangleShape shade(size);
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(shade);

    sf::Text title(font_, utf8("Новый уровень! Выбери улучшение (1, 2 или 3)"), 24);
    const sf::FloatRect titleBounds = title.getLocalBounds();
    title.setPosition({(size.x - titleBounds.size.x) / 2.f, 80.f});
    window.draw(title);

    constexpr float cardWidth = 230.f;
    constexpr float cardHeight = 200.f;
    constexpr float gap = 25.f;

    const float totalWidth = 3.f * cardWidth + 2.f * gap;
    const float startX = (size.x - totalWidth) / 2.f;
    const float cardY = (size.y - cardHeight) / 2.f;

    for (std::size_t i = 0; i < choices_.size(); ++i) {
        const UpgradeId id = choices_[i];
        const float x = startX + static_cast<float>(i) * (cardWidth + gap);

        sf::RectangleShape card({cardWidth, cardHeight});
        card.setPosition({x, cardY});
        card.setFillColor(sf::Color(40, 40, 70, 240));
        card.setOutlineColor(sf::Color(220, 220, 255));
        card.setOutlineThickness(2.f);
        window.draw(card);
        
        const int level = progression_.itemLevel(id);
        std::string status;
        if (level == 0)
            status = "Новое!";
        else
            status = "Уровень " + std::to_string(level) + " -> " + std::to_string(level + 1);

        sf::Text nameText(font_, utf8(std::to_string(i + 1) + ". " + progression_.nameOf(id)), 22);
        nameText.setPosition({x + 12.f, cardY + 12.f});
        window.draw(nameText);

        sf::Text statusText(font_, utf8(status), 18);
        statusText.setFillColor(sf::Color(255, 220, 80));
        statusText.setPosition({x + 12.f, cardY + 50.f});
        window.draw(statusText);

        sf::Text descriptionText(font_, utf8(describe(id)), 16);
        descriptionText.setPosition({x + 12.f, cardY + 90.f});
        window.draw(descriptionText);
    }
}

std::string Game::describe(UpgradeId id) const {
    switch (id) {
        case UpgradeId::Sword:
            return "Меч больше и \nбьёт чаще";
        case UpgradeId::Staff:
            return "Посох стреляет в\nближайшего врага\nи бьёт сильнее";
        case UpgradeId::Aura:
            return "Круг урона вокруг\nигрока, растёт\nс уровнем";
        case UpgradeId::SpeedTome:
            return "+10% к скорости\nперсонажа";
        case UpgradeId::HealthTome:
            return "+20 к макс. здоровью\nи лечение на 20";
        case UpgradeId::AttackSpeedTome:
            return "+10% к скорости\nвсех атак";
    }
    return "";
}