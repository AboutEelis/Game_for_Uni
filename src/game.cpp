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

Game::Game(sf::Vector2f windowSize) : windowSize_(windowSize) {
    player_.setCenter(windowSize / 2.f);
    enemies_.setPlayer(&player_);

    fontLoaded_ = font_.openFromFile(std::string(ASSETS_DIR) + "font.ttf");
    if (!fontLoaded_)
        std::cerr << "Не удалось загрузить assets/font.ttf\n";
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
        if (state_ == State::GameOver) {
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
    confetti_.update(dt);

    if (state_ == State::GameOver) {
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
        confetti_.burst(windowSize_);
        return;
    }

    survivalTime_ += dt;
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

    player_.update(dt, windowSize);

    enemies_.update(dt);

    const sf::FloatRect playerBounds = player_.getBounds();
    const sf::Vector2f playerCenter{
        playerBounds.position.x + playerBounds.size.x / 2.f,
        playerBounds.position.y + playerBounds.size.y / 2.f
    };

    // Список целей для оружия. Индекс в списке = номер врага.
    const std::vector<sf::FloatRect> targets = enemies_.getBounds();

    // Удар по врагу; если враг умер, на его месте появляется камень опыта
    const auto hitEnemy = [&](std::size_t index, float amount) {
        if (!enemies_.damageEnemy(index, amount))
            return;

        const sf::FloatRect& bounds = targets[index];
        gems_.spawn(
            {bounds.position.x + bounds.size.x / 2.f, bounds.position.y + bounds.size.y / 2.f},
            xpPerKill_
        );
    };

    // Меч (есть всегда)
    const int swordLevel = level(UpgradeId::Sword);
    sword_.setLevel(swordLevel);
    const float swordDamage = 12.f + 4.f * static_cast<float>(swordLevel - 1);
    for (std::size_t index : sword_.update(dt, playerBounds, player_.isFacingRight(), targets))
        hitEnemy(index, swordDamage);

    // Остальное оружие работает после того, как его выбрали в прокачке
    if (const int staffLevel = level(UpgradeId::Staff); staffLevel > 0) {
        staff_.setLevel(staffLevel);

        for (const StaffHit& hit : staff_.update(dt, playerCenter, targets))
            hitEnemy(hit.targetIndex, hit.damage);
    }

    if (const int auraLevel = level(UpgradeId::Aura); auraLevel > 0) {
        aura_.setLevel(auraLevel);

        for (const StaffHit& hit : aura_.update(dt, playerCenter, targets))
            hitEnemy(hit.targetIndex, hit.damage);
    }

    if (const int dvdLevel = level(UpgradeId::Dvd); dvdLevel > 0) {
        dvd_.setLevel(dvdLevel);

        for (const StaffHit& hit : dvd_.update(dt, windowSize, targets))
            hitEnemy(hit.targetIndex, hit.damage);
    }

    if (const int orbitLevel = level(UpgradeId::Orbit); orbitLevel > 0) {
        orbit_.setLevel(orbitLevel);

        for (const StaffHit& hit : orbit_.update(dt, playerCenter, targets))
            hitEnemy(hit.targetIndex, hit.damage);
    }

    // Статистика убийств
    totalKills_ += enemies_.countKills();

    // Камни опыта: подбираются касанием, а вблизи сами летят к игроку
    const int collectedXp = gems_.update(dt, playerCenter, windowSize);
    if (collectedXp > 0)
        progression_.gainXp(collectedXp);

    // Урон игроку, пока его касается хотя бы один враг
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
    // Оружие рисуем только пока герой жив
    const bool alive = state_ == State::Playing || state_ == State::ChoosingUpgrade;

    if (alive)
        aura_.draw(window);

    gems_.draw(window);
    enemies_.draw(window);

    if (alive) {
        dvd_.draw(window);
        orbit_.draw(window);
        staff_.draw(window);
        sword_.draw(window);
    }

    player_.draw(window);
    blood_.draw(window);

    drawHud(window);
    drawInventory(window);

    if (state_ == State::ChoosingUpgrade)
        drawUpgradeMenu(window);

    if (state_ == State::GameOver)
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
    const float width = static_cast<float>(window.getSize().x);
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
        level.setPosition({8.f, 16.f});
        window.draw(level);
        sf::Text timeText(font_, utf8(formatTime(survivalTime_)), 24);
        timeText.setOutlineColor(sf::Color::Black);
        timeText.setOutlineThickness(2.f);
        const sf::FloatRect timeBounds = timeText.getLocalBounds();
        timeText.setPosition({(width - timeBounds.size.x) / 2.f - timeBounds.position.x, 16.f});
        window.draw(timeText);
    }
}

void Game::drawInventory(sf::RenderWindow& window) {
    constexpr float cell = 40.f;
    constexpr float gap = 4.f;
    constexpr float iconSize = 32.f;
    constexpr int slots = Progression::maxSlots;

    const float rowWidth = static_cast<float>(slots) * (cell + gap) - gap;
    const float startX = windowSize_.x - rowWidth - 8.f;

    const UpgradeKind kinds[] = {UpgradeKind::Weapon, UpgradeKind::Tome};
    const sf::Color outlines[] = {sf::Color(255, 170, 60), sf::Color(90, 170, 255)};

    // Верхний ряд: оружие, нижний: тома
    for (std::size_t row = 0; row < 2; ++row) {
        const std::vector<UpgradeId>& owned = progression_.ownedItems(kinds[row]);

        for (std::size_t slot = 0; slot < static_cast<std::size_t>(slots); ++slot) {
            const sf::Vector2f position{
                startX + static_cast<float>(slot) * (cell + gap),
                22.f + static_cast<float>(row) * (cell + gap)
            };

            const bool filled = slot < owned.size();

            sf::RectangleShape box({cell, cell});
            box.setPosition(position);
            box.setFillColor(sf::Color(20, 20, 30, 170));
            box.setOutlineThickness(2.f);
            box.setOutlineColor(filled ? outlines[row] : sf::Color(90, 90, 110, 200));
            window.draw(box);

            if (!filled)
                continue;

            icons_.draw(
                window, owned[slot],
                {position.x + (cell - iconSize) / 2.f, position.y + (cell - iconSize) / 2.f},
                iconSize
            );

            // Уровень предмета в правом нижнем углу ячейки
            if (fontLoaded_) {
                sf::Text levelText(font_, std::to_string(progression_.itemLevel(owned[slot])), 13);
                levelText.setOutlineColor(sf::Color::Black);
                levelText.setOutlineThickness(2.f);

                const sf::FloatRect b = levelText.getLocalBounds();
                levelText.setPosition({
                    position.x + cell - b.size.x - 5.f - b.position.x,
                    position.y + cell - b.size.y - 8.f - b.position.y
                });
                window.draw(levelText);
            }
        }
    }
}

void Game::drawUpgradeMenu(sf::RenderWindow& window) {
    if (!fontLoaded_)
        return;

    // Затемнение игры
    sf::RectangleShape shade(windowSize_);
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    window.draw(shade);

    // Конфетти над затемнением, но под карточками
    confetti_.draw(window);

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

        // Иконка слева сверху
        constexpr float iconSize = 64.f;
        const sf::Vector2f iconPosition{rect.position.x + 12.f, rect.position.y + 12.f};

        if (healOnly_) {
            // У лечения своей иконки нет: красный крест
            sf::RectangleShape bar({44.f, 14.f});
            bar.setFillColor(sf::Color(220, 50, 50));
            bar.setOrigin({22.f, 7.f});
            bar.setPosition({iconPosition.x + iconSize / 2.f, iconPosition.y + iconSize / 2.f});
            window.draw(bar);

            bar.setRotation(sf::degrees(90.f));
            window.draw(bar);
        } else {
            icons_.draw(window, choices_[i], iconPosition, iconSize);
        }

        // Название справа от иконки; длинное переносим по последнему пробелу
        const float nameLeft = iconPosition.x + iconSize + 10.f;
        const float nameMaxWidth = rect.position.x + rect.size.x - 14.f - nameLeft;

        sf::Text nameText(font_, utf8(name), 20);
        if (nameText.getLocalBounds().size.x > nameMaxWidth) {
            const std::size_t space = name.rfind(' ');
            if (space != std::string::npos) {
                std::string wrapped = name;
                wrapped[space] = '\n';
                nameText.setString(utf8(wrapped));
            }
        }

        const sf::FloatRect nameBounds = nameText.getLocalBounds();
        nameText.setPosition({
            nameLeft - nameBounds.position.x,
            iconPosition.y + (iconSize - nameBounds.size.y) / 2.f - nameBounds.position.y
        });
        window.draw(nameText);

        // Номер клавиши в правом верхнем углу карточки
        sf::Text keyText(font_, std::to_string(i + 1), 16);
        keyText.setFillColor(sf::Color(180, 180, 200));
        keyText.setPosition({rect.position.x + rect.size.x - 20.f, rect.position.y + 3.f});
        window.draw(keyText);

        sf::Text statusText(font_, utf8(status), 18);
        statusText.setFillColor(sf::Color(255, 220, 80));
        statusText.setPosition({rect.position.x + 12.f, rect.position.y + 88.f});
        window.draw(statusText);

        sf::Text descriptionText(font_, utf8(description), 15);
        descriptionText.setPosition({rect.position.x + 12.f, rect.position.y + 118.f});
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

    sf::Text title(font_, utf8("Игра окончена"), 44);
    title.setFillColor(sf::Color(220, 40, 40));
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

    // Кнопки. Позже «Выйти» станет «В меню».
    const std::string labels[] = {"Начать заново (R)", "Выйти (Esc)"};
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