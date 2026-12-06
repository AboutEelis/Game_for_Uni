#include "game.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::string formatTime(float totalSeconds) {
    const int total = static_cast<int>(totalSeconds);
    const int minutes = total / 60;
    const int seconds = total % 60;

    return std::to_string(minutes) + ":" + (seconds < 10 ? "0" : "") + std::to_string(seconds);
}

sf::String utf8(const std::string& text) {
    return sf::String::fromUtf8(text.begin(), text.end());
}
}

Game::Game(float matchDurationSeconds)
    : matchDuration_(std::max(10.f, matchDurationSeconds)),
      remainingTime_(matchDuration_) {
    player_.setPosition(worldSize_ / 2.f);
    enemies_.setWorldSize(worldSize_);
    enemies_.setPlayer(&player_);
    buildMapVisuals();
    updateCamera(windowSize_);

    fontLoaded_ = font_.openFromFile(std::string(ASSETS_DIR) + "font.ttf");
    if (!fontLoaded_)
        std::cerr << "Не удалось загрузить assets/font.ttf\n";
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

std::size_t Game::cardCount() const {
    return healOnly_ ? 1 : choices_.size();
}

sf::FloatRect Game::cardRect(std::size_t index) const {
    constexpr float cardWidth = 240.f;
    constexpr float cardHeight = 200.f;
    constexpr float gap = 20.f;

    const std::size_t count = cardCount();
    const float totalWidth = static_cast<float>(count) * cardWidth
                           + static_cast<float>(count > 0 ? count - 1 : 0) * gap;

    const float startX = (windowSize_.x - totalWidth) / 2.f;
    const float y = (windowSize_.y - cardHeight) / 2.f;

    return sf::FloatRect(
        {startX + static_cast<float>(index) * (cardWidth + gap), y},
        {cardWidth, cardHeight}
    );
}

void Game::chooseCard(std::size_t index) {
    if (index >= cardCount())
        return;

    if (healOnly_) {
        player_.heal(healAmount_);
        progression_.consumeChoice();
    } else {
        if (!progression_.choose(choices_[index]))
            return;
    }

    choices_.clear();
    healOnly_ = false;
    state_ = State::Playing;
}

void Game::handleEvent(const sf::Event& event) {
    if (state_ == State::GameOver || state_ == State::Victory) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key->scancode == sf::Keyboard::Scan::R || key->scancode == sf::Keyboard::Scan::Enter)
                restartRequested_ = true;
            else if (key->scancode == sf::Keyboard::Scan::Escape)
                quitRequested_ = true;
            return;
        }

        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (click->button != sf::Mouse::Button::Left)
                return;

            const sf::Vector2f point(click->position);

            if (buttonRect(0).contains(point))
                restartRequested_ = true;
            else if (buttonRect(1).contains(point))
                quitRequested_ = true;
        }
        return;
    }

    if (state_ != State::ChoosingUpgrade)
        return;

    // Клавиши 1, 2, 3
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->scancode == sf::Keyboard::Scan::Num1 || key->scancode == sf::Keyboard::Scan::Numpad1)
            chooseCard(0);
        else if (key->scancode == sf::Keyboard::Scan::Num2 || key->scancode == sf::Keyboard::Scan::Numpad2)
            chooseCard(1);
        else if (key->scancode == sf::Keyboard::Scan::Num3 || key->scancode == sf::Keyboard::Scan::Numpad3)
            chooseCard(2);
        return;
    }

    // ЛКМ по карточке
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (click->button != sf::Mouse::Button::Left)
            return;

        const sf::Vector2f point(click->position);

        for (std::size_t i = 0; i < cardCount(); ++i) {
            if (cardRect(i).contains(point)) {
                chooseCard(i);
                return;
            }
        }
    }
}

void Game::update(float dt, sf::Vector2f windowSize) {
    windowSize_ = windowSize;
    updateCamera(windowSize);

    if (state_ == State::GameOver || state_ == State::Victory) {
        blood_.update(dt);
        return;
    }

    if (state_ == State::Dying) {
        blood_.update(dt);

        if (player_.updateDeathAnimation(dt))
            state_ = State::GameOver;
        return;
    }

    if (state_ == State::ChoosingUpgrade)
        return;

    if (progression_.hasPendingChoice()) {
        choices_ = progression_.makeChoices();
        healOnly_ = choices_.empty();  // всё прокачано: предлагаем лечение
        state_ = State::ChoosingUpgrade;
        return;
    }

    survivalTime_ += dt;
    remainingTime_ = std::max(0.f, remainingTime_ - dt);
    if (remainingTime_ <= 0.f) {
        state_ = State::Victory;
        return;
    }

    blood_.update(dt);

    const auto level = [this](UpgradeId id) { return progression_.itemLevel(id); };

    // Тома
    const float moveSpeed = 1.f + 0.08f * static_cast<float>(level(UpgradeId::SpeedTome));
    const float attackSpeed = 1.f + 0.10f * static_cast<float>(level(UpgradeId::AttackSpeedTome));
    const float sizeMult = 1.f + 0.10f * static_cast<float>(level(UpgradeId::SizeTome));
    const float projectileSpeed = 1.f + 0.10f * static_cast<float>(level(UpgradeId::ProjectileSpeedTome));
    const float regenPerSecond = 0.5f * static_cast<float>(level(UpgradeId::RegenTome));

    player_.setSpeedMult(moveSpeed);
    player_.setMaxHealth(100.f + 20.f * static_cast<float>(level(UpgradeId::HealthTome)));
    player_.heal(regenPerSecond * dt);

    // Тома действуют на всё оружие
    sword_.setSpeedMult(attackSpeed);
    sword_.setSizeMult(sizeMult);

    staff_.setSpeedMult(attackSpeed);
    staff_.setSizeMult(sizeMult);
    staff_.setProjectileSpeedMult(projectileSpeed);

    aura_.setSpeedMult(attackSpeed);
    aura_.setSizeMult(sizeMult);

    dvd_.setSpeedMult(attackSpeed);
    dvd_.setSizeMult(sizeMult);
    dvd_.setProjectileSpeedMult(projectileSpeed);

    orbit_.setSpeedMult(attackSpeed);
    orbit_.setSizeMult(sizeMult);
    orbit_.setProjectileSpeedMult(projectileSpeed);

    player_.update(dt, worldSize_);
    updateCamera(windowSize);

    enemies_.setElapsedTime(survivalTime_);
    enemies_.setMaxEnemies(std::min(30, 15 + static_cast<int>(survivalTime_ / 15.f)));
    enemies_.update(dt);

    const sf::FloatRect playerBounds = player_.getBounds();
    const sf::Vector2f playerCenter{
        playerBounds.position.x + playerBounds.size.x / 2.f,
        playerBounds.position.y + playerBounds.size.y / 2.f
    };

    // Список целей для оружия. Индекс в списке = номер врага.
    const std::vector<sf::FloatRect> targets = enemies_.getBounds();

    // Меч (есть всегда)
    const int swordLevel = level(UpgradeId::Sword);
    sword_.setLevel(swordLevel);
    const float swordDamage = 12.f + 4.f * static_cast<float>(swordLevel - 1);
    for (std::size_t index : sword_.update(dt, playerBounds, player_.isFacingRight(), targets))
        enemies_.damageEnemy(index, swordDamage);

    // Остальное оружие работает после того, как его выбрали в прокачке
    if (const int staffLevel = level(UpgradeId::Staff); staffLevel > 0) {
        staff_.setLevel(staffLevel);

        for (const StaffHit& hit : staff_.update(dt, playerCenter, targets))
            enemies_.damageEnemy(hit.targetIndex, hit.damage);
    }

    if (const int auraLevel = level(UpgradeId::Aura); auraLevel > 0) {
        aura_.setLevel(auraLevel);

        for (const StaffHit& hit : aura_.update(dt, playerCenter, targets))
            enemies_.damageEnemy(hit.targetIndex, hit.damage);
    }

    if (const int dvdLevel = level(UpgradeId::Dvd); dvdLevel > 0) {
        dvd_.setLevel(dvdLevel);

        const sf::FloatRect cameraBounds(camera_.getCenter() - camera_.getSize() / 2.f, camera_.getSize());
        for (const StaffHit& hit : dvd_.update(dt, cameraBounds, targets))
            enemies_.damageEnemy(hit.targetIndex, hit.damage);
    }

    if (const int orbitLevel = level(UpgradeId::Orbit); orbitLevel > 0) {
        orbit_.setLevel(orbitLevel);

        for (const StaffHit& hit : orbit_.update(dt, playerCenter, targets))
            enemies_.damageEnemy(hit.targetIndex, hit.damage);
    }

    // Опыт за убитых в этом кадре
    const int kills = enemies_.countKills();
    if (kills > 0) {
        totalKills_ += kills;
        progression_.gainXp(kills * xpPerKill_);
    }

    // Урон игроку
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
        blood_.spawnBurst(playerCenter, bloodPerHit_);
        damageCooldown_ = damageInterval_;
    } else if (!touching) {
        damageCooldown_ = 0.f;
    }

    // Смерть
    if (player_.isDead()) {
        player_.startDeath();
        blood_.spawnBurst(playerCenter, 30);
        state_ = State::Dying;
    }
}

void Game::draw(sf::RenderWindow& window) {
    const sf::View previousView = window.getView();
    window.setView(camera_);

    window.draw(mapTiles_);
    window.draw(mapBorder_);

    // Оружие рисуем только пока герой жив
    const bool alive = state_ == State::Playing || state_ == State::ChoosingUpgrade;

    if (alive)
        aura_.draw(window);

    enemies_.draw(window);

    if (alive) {
        dvd_.draw(window);
        orbit_.draw(window);
        staff_.draw(window);
        sword_.draw(window);
    }

    player_.draw(window);
    blood_.draw(window);

    window.setView(previousView);

    drawHud(window);

    if (state_ == State::ChoosingUpgrade)
        drawUpgradeMenu(window);

    if (state_ == State::GameOver || state_ == State::Victory)
        drawGameOver(window);
}

// Две кнопки друг под другом по центру
sf::FloatRect Game::buttonRect(std::size_t index) const {
    constexpr float width = 300.f;
    constexpr float height = 56.f;
    constexpr float gap = 20.f;

    return sf::FloatRect(
        {(windowSize_.x - width) / 2.f, 300.f + static_cast<float>(index) * (height + gap)},
        {width, height}
    );
}

void Game::drawHud(sf::RenderWindow& window) {
    const sf::Vector2f viewSize = window.getView().getSize();
    const float width = viewSize.x;
    const float ratio = std::clamp(
        static_cast<float>(progression_.xp()) / static_cast<float>(progression_.xpRequired()),
        0.f, 1.f
    );

    // Полоска опыта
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
        level.setPosition({8.f, 20.f});
        window.draw(level);

        sf::Text timeText(font_, utf8(formatTime(remainingTime_)), 24);
        if (remainingTime_ <= 30.f)
            timeText.setFillColor(sf::Color(255, 220, 80));
        timeText.setOutlineColor(sf::Color::Black);
        timeText.setOutlineThickness(2.f);

        const sf::FloatRect timeBounds = timeText.getLocalBounds();
        const float pillWidth = timeBounds.size.x + 28.f;
        const float pillHeight = timeBounds.size.y + 12.f;
        const float pillX = (width - pillWidth) / 2.f;
        const float pillY = 26.f;

        sf::RectangleShape timePill({pillWidth, pillHeight});
        timePill.setPosition({pillX, pillY});
        timePill.setFillColor(sf::Color(20, 20, 20, 150));
        window.draw(timePill);

        timeText.setPosition({
            (width - timeBounds.size.x) / 2.f - timeBounds.position.x,
            pillY + 6.f - timeBounds.position.y
        });
        window.draw(timeText);
    }
}

void Game::drawUpgradeMenu(sf::RenderWindow& window) {
    if (!fontLoaded_)
        return;

    const sf::Vector2f size(window.getSize());

    // Затемнение игры
    sf::RectangleShape shade(size);
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(shade);

    // Заголовок и подсказка по центру
    const std::string titleString = healOnly_
        ? "Всё улучшено! Можно подлечиться"
        : "Новый уровень! Выбери улучшение";

    sf::Text title(font_, utf8(titleString), 24);
    const sf::FloatRect titleBounds = title.getLocalBounds();
    title.setPosition({(windowSize_.x - titleBounds.size.x) / 2.f, 80.f});
    window.draw(title);

    sf::Text hint(font_, utf8("Клавиши 1-3 или клик мышью"), 16);
    const sf::FloatRect hintBounds = hint.getLocalBounds();
    hint.setFillColor(sf::Color(200, 200, 200));
    hint.setPosition({(windowSize_.x - hintBounds.size.x) / 2.f, 115.f});
    window.draw(hint);


    const sf::Vector2f mouse(sf::Mouse::getPosition(window));

    for (std::size_t i = 0; i < cardCount(); ++i) {
        const sf::FloatRect rect = cardRect(i);

        std::string name;
        std::string status;
        std::string description;

        if (healOnly_) {
            name = "Лечение";
            status = "Всё улучшено!";
            description = "Восстанавливает\n" + std::to_string(static_cast<int>(healAmount_)) + " здоровья";
        } else {
            const UpgradeId id = choices_[i];
            const int level = progression_.itemLevel(id);

            name = progression_.nameOf(id);

            if (level == 0)
                status = "Новое!";
            else
                status = "Уровень " + std::to_string(level) + " -> " + std::to_string(level + 1);

            description = describe(id, level + 1);
        }

        // Карточка (подсвечивается, когда на неё наведена мышь)
        const bool hovered = rect.contains(mouse);

        sf::RectangleShape card(rect.size);
        card.setPosition(rect.position);
        card.setFillColor(hovered ? sf::Color(70, 70, 120, 245) : sf::Color(40, 40, 70, 240));
        card.setOutlineColor(hovered ? sf::Color(255, 220, 80) : sf::Color(220, 220, 255));
        card.setOutlineThickness(2.f);
        window.draw(card);

        sf::Text nameText(font_, utf8(std::to_string(i + 1) + ". " + name), 22);
        nameText.setPosition({rect.position.x + 12.f, rect.position.y + 12.f});
        window.draw(nameText);

        sf::Text statusText(font_, utf8(status), 18);
        statusText.setFillColor(sf::Color(255, 220, 80));
        statusText.setPosition({rect.position.x + 12.f, rect.position.y + 50.f});
        window.draw(statusText);

        sf::Text descriptionText(font_, utf8(description), 15);
        descriptionText.setPosition({rect.position.x + 12.f, rect.position.y + 90.f});
        window.draw(descriptionText);
    }
}

std::string Game::describe(UpgradeId id, int nextLevel) const {
    switch (id) {
        case UpgradeId::Sword:
            return "Меч больше и\nбьёт сильнее";
        case UpgradeId::Staff:
            if (nextLevel == 4 || nextLevel == 8)
                return "+1 снаряд в залпе!\nИ урон растёт";
            if (nextLevel == 1)
                return "Стреляет в ближайшего\nврага.";
            return "Посох бьёт сильнее";
        case UpgradeId::Aura:
            return "Круг урона вокруг\nигрока, растёт\nс уровнем";
        case UpgradeId::Dvd:
            if (nextLevel == 4 || nextLevel == 8)
                return "+1 логотип!\nИ урон растёт";
            if (nextLevel == 1)
                return "Летает по экрану и\nотскакивает от стен.\nНа 4 и 8 ур. +1 логотип";
            return "Логотип больше,\nбыстрее и бьёт\nсильнее";
        case UpgradeId::Orbit:
            if (nextLevel == 2 || nextLevel == 4 || nextLevel == 6 || nextLevel == 8)
                return "+1 шар в орбите!\nУрон и скорость растут";
            if (nextLevel == 1)
                return "Шары кружат вокруг\nигрока. +1 шар на\n2, 4, 6 и 8 уровнях";
            return "Появляются чаще,\nбьют сильнее и\nвращаются быстрее";
        case UpgradeId::SpeedTome:
            return "+8% к скорости\nперсонажа";
        case UpgradeId::HealthTome:
            return "+20 к макс. здоровью\nи лечение на 20";
        case UpgradeId::AttackSpeedTome:
            return "+10% к скорости\nвсех атак";
        case UpgradeId::SizeTome:
            return "+10% к размеру\nоружия и снарядов";
        case UpgradeId::RegenTome:
            return "+0.5 здоровья\nв секунду";
        case UpgradeId::ProjectileSpeedTome:
            return "+10% к скорости\nснарядов оружия";
    }
    return "";
}

void Game::drawGameOver(sf::RenderWindow& window) {
    if (!fontLoaded_)
        return;

    sf::RectangleShape shade(windowSize_);
    shade.setFillColor(sf::Color(0, 0, 0, 180));
    window.draw(shade);

    const bool victory = (state_ == State::Victory);
    sf::Text title(font_, utf8(victory ? "Победа!" : "Игра окончена"), 44);
    title.setFillColor(victory ? sf::Color(110, 230, 110) : sf::Color(220, 40, 40));
    const sf::FloatRect titleBounds = title.getLocalBounds();
    title.setPosition({(windowSize_.x - titleBounds.size.x) / 2.f, 120.f});
    window.draw(title);

    // Статистика
    const std::string statsString =
        "Время: " + formatTime(survivalTime_)
        + "    Уровень: " + std::to_string(progression_.playerLevel())
        + "    Убито: " + std::to_string(totalKills_);

    sf::Text stats(font_, utf8(statsString), 20);
    const sf::FloatRect statsBounds = stats.getLocalBounds();
    stats.setPosition({(windowSize_.x - statsBounds.size.x) / 2.f, 200.f});
    window.draw(stats);

    const std::string labels[] = {"Начать заново (R)", "В меню (Esc)"};
    const sf::Vector2f mouse(sf::Mouse::getPosition(window));

    for (std::size_t i = 0; i < 2; ++i) {
        const sf::FloatRect rect = buttonRect(i);
        const bool hovered = rect.contains(mouse);

        sf::RectangleShape button(rect.size);
        button.setPosition(rect.position);
        button.setFillColor(hovered ? sf::Color(70, 70, 120, 245) : sf::Color(40, 40, 70, 240));
        button.setOutlineColor(hovered ? sf::Color(255, 220, 80) : sf::Color(220, 220, 255));
        button.setOutlineThickness(2.f);
        window.draw(button);

        sf::Text label(font_, utf8(labels[i]), 22);
        const sf::FloatRect b = label.getLocalBounds();
        label.setPosition({
            rect.position.x + (rect.size.x - b.size.x) / 2.f - b.position.x,
            rect.position.y + (rect.size.y - b.size.y) / 2.f - b.position.y
        });
        window.draw(label);
    }
}