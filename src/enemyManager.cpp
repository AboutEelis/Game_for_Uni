#include "enemyManager.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <string>
#include <utility>

#include "player.hpp"

namespace {
std::mt19937 rng{std::random_device{}()};

constexpr float kEnemyMaxSpeed = 450.f;
constexpr float kTwoPi = 6.2831853f;

struct EnemyConfig {
    float size;
    sf::Color color;
    float baseSpeed;
    int speedVariance;
    float health;
    float mass;
    float radius;
};

EnemyConfig configForType(EnemyType type) {
    switch (type) {
        case EnemyType::Cockroach:
            return {30.f, sf::Color(255, 190, 40), 105.f, 30, 18.f, 0.55f, 16.f};
        case EnemyType::Dolg:
            return {58.f, sf::Color(130, 45, 180), 38.f, 18, 150.f, 3.0f, 29.f};
        case EnemyType::Session:
            return {180.f, sf::Color(255, 255, 255), 260.f, 30, 100000.f, 8.0f, 90.f};
        case EnemyType::Deepseek:
            return {50.f, sf::Color(70, 140, 220), 50.f, 30, 48.f, 1.15f, 25.f};
        case EnemyType::Claude:
            return {48.f, sf::Color(210, 120, 90), 52.f, 32, 44.f, 1.1f, 24.f};
        case EnemyType::Gemini:
            return {50.f, sf::Color(80, 170, 150), 48.f, 34, 46.f, 1.12f, 25.f};
        case EnemyType::Chatgpt:
        default:
            return {48.f, sf::Color(220, 50, 50), 50.f, 40, 42.f, 1.0f, 24.f};
    }
}

sf::Texture& textureForType(EnemyType type) {
    static sf::Texture chatgpt;
    static sf::Texture claude;
    static sf::Texture gemini;
    static sf::Texture deepseek;
    static sf::Texture cockroach;
    static sf::Texture dolg;
    static sf::Texture session;
    static bool loaded = false;

    if (!loaded) {
        loaded = true;
        const std::string dir = std::string(ASSETS_DIR) + "enemies/";
        if (!chatgpt.loadFromFile(dir + "chatgpt.png")) std::cerr << "Не удалось загрузить " << dir << "chatgpt.png\n";
        if (!claude.loadFromFile(dir + "claude.png")) std::cerr << "Не удалось загрузить " << dir << "claude.png\n";
        if (!gemini.loadFromFile(dir + "gemini.png")) std::cerr << "Не удалось загрузить " << dir << "gemini.png\n";
        if (!deepseek.loadFromFile(dir + "deepseek.png")) std::cerr << "Не удалось загрузить " << dir << "deepseek.png\n";
        if (!cockroach.loadFromFile(dir + "cockroach.png")) std::cerr << "Не удалось загрузить " << dir << "cockroach.png\n";
        if (!dolg.loadFromFile(dir + "dolg.png")) std::cerr << "Не удалось загрузить " << dir << "dolg.png\n";
        if (!session.loadFromFile(dir + "session.png")) std::cerr << "Не удалось загрузить " << dir << "session.png\n";

        chatgpt.setSmooth(true);
        claude.setSmooth(true);
        gemini.setSmooth(true);
        deepseek.setSmooth(true);
        cockroach.setSmooth(true);
        dolg.setSmooth(true);
        session.setSmooth(true);
    }

    switch (type) {
        case EnemyType::Claude: return claude;
        case EnemyType::Gemini: return gemini;
        case EnemyType::Deepseek: return deepseek;
        case EnemyType::Cockroach: return cockroach;
        case EnemyType::Dolg: return dolg;
        case EnemyType::Session: return session;
        case EnemyType::Chatgpt:
        default: return chatgpt;
    }
}

sf::Vector2f computeFallbackNormal(std::size_t i, std::size_t j) {
    const float angle = static_cast<float>((i * 7 + j * 13) % 16) * 0.3926991f;
    return {std::cos(angle), std::sin(angle)};
}

sf::Vector2f computeCollisionNormal(
    const sf::Vector2f& delta, float dist, std::size_t i, std::size_t j) {
    return (dist > 0.0001f) ? (delta / dist) : computeFallbackNormal(i, j);
}

struct PairContact {
    sf::Vector2f normal;
    float dist;
    float collisionDist;
    float invMassA;
    float invMassB;
    float invMassSum;
};

bool computePairContact(
    const Enemy& a, const Enemy& b, std::size_t i, std::size_t j, PairContact& out) {
    if (a.isDead() || b.isDead())
        return false;

    const float collisionDist = a.getRadius() + b.getRadius();
    const float maxDistSq = collisionDist * collisionDist;
    const sf::Vector2f delta = b.getCenter() - a.getCenter();
    const float distSq = delta.x * delta.x + delta.y * delta.y;
    if (distSq >= maxDistSq)
        return false;

    out.invMassA = (a.getMass() > 0.f) ? 1.f / a.getMass() : 0.f;
    out.invMassB = (b.getMass() > 0.f) ? 1.f / b.getMass() : 0.f;
    out.invMassSum = out.invMassA + out.invMassB;
    if (out.invMassSum <= 0.f)
        return false;

    out.dist = std::sqrt(distSq);
    out.collisionDist = collisionDist;
    out.normal = computeCollisionNormal(delta, out.dist, i, j);
    return true;
}

void applyNormalBounceImpulse(
    Enemy& a, Enemy& b, const sf::Vector2f& normal, float invMassSum,
    float restitution, float minShoveDeltaV = 0.f, float shoveThreshold = 15.f) {
    const sf::Vector2f relativeVelocity = b.getVelocity() - a.getVelocity();
    const float velAlongNormal = relativeVelocity.x * normal.x + relativeVelocity.y * normal.y;
    if (velAlongNormal < 0.f) {
        float deltaV = -(1.f + restitution) * velAlongNormal;
        if (minShoveDeltaV > 0.f && -velAlongNormal > shoveThreshold) {
            deltaV = std::max(deltaV, minShoveDeltaV);
        }
        const sf::Vector2f impulse = normal * (deltaV / invMassSum);
        a.applyImpulse(-impulse);
        b.applyImpulse(impulse);
    }
}
}

Enemy::Enemy(EnemyType enemyType, bool enhanced)
    : shape{},
      sprite_(textureForType(enemyType)),
      type(enemyType),
      enhanced(enhanced),
      velocity{0.f, 0.f},
      speed(0.f),
      mass(1.f),
      collisionRadius(12.75f),
      health(35.f),
      dead(false) {
    EnemyConfig cfg = configForType(enemyType);
    if (enhanced) {
        cfg.size *= 1.30f;
        cfg.health *= 1.75f;
        cfg.radius *= 1.25f;
        cfg.mass *= 1.8f;
    }

    speed = cfg.baseSpeed + static_cast<float>(rng() % static_cast<unsigned int>(cfg.speedVariance));
    mass = cfg.mass;
    collisionRadius = cfg.radius;
    health = cfg.health;

    shape.setSize({cfg.size, cfg.size});
    shape.setFillColor(sf::Color::Transparent);
    shape.setOutlineThickness(0.f);

    sf::Texture& texture = textureForType(enemyType);
    const sf::Vector2u textureSize = texture.getSize();
    const float maxDimension = std::max(textureSize.x, textureSize.y);
    const float scale = cfg.size / static_cast<float>(maxDimension);
    sprite_.setOrigin({textureSize.x / 2.f, textureSize.y / 2.f});
    baseSpriteScale = {scale, scale};
    sprite_.setScale(baseSpriteScale);
    animationPhase = static_cast<float>(rng() % 628) / 100.f;
    shape.setPosition({
        static_cast<float>(rng() % 700 + 40),
        static_cast<float>(rng() % 500 + 40)
    });
    sprite_.setPosition(shape.getPosition() + shape.getSize() / 2.f);
}

bool Enemy::isDead() const {
    return dead;
}

void Enemy::takeDamage(float amount, sf::Vector2f knockback) {
    health -= amount;
    hitFlashTimer = 0.12f;
    sprite_.setColor(sf::Color::White);

    if (knockback.x != 0.f || knockback.y != 0.f)
        velocity += knockback;

    if (health <= 0.f) {
        dead = true;
        hitFlashTimer = 0.f;
    }
}

sf::FloatRect Enemy::getBounds() const {
    return dead ? sf::FloatRect{} : shape.getGlobalBounds();
}

sf::Vector2f Enemy::getCenter() const {
    return shape.getPosition() + shape.getSize() / 2.f;
}

sf::Vector2f Enemy::getVelocity() const {
    return velocity;
}

float Enemy::getMass() const {
    return mass;
}

EnemyType Enemy::getType() const {
    return type;
}

float Enemy::getRadius() const {
    return collisionRadius;
}

void Enemy::move(const sf::Vector2f& offset) {
    shape.move(offset);
    sprite_.move(offset);
}

void Enemy::setPosition(sf::Vector2f position) {
    shape.setPosition(position);
    sprite_.setPosition(position + shape.getSize() / 2.f);
}

void Enemy::applyImpulse(const sf::Vector2f& impulse) {
    if (mass > 0.f) {
        velocity += impulse / mass;
    }
}

void Enemy::update(float dt, const sf::Vector2f& targetPosition) {
    if (dead)
        return;

    dt = std::clamp(dt, 0.f, 0.05f);

    const sf::Vector2f direction = targetPosition - getCenter();
    const float distance = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    const sf::Vector2f desiredVelocity =
        (distance > 0.0001f) ? (direction / distance) * speed : sf::Vector2f{0.f, 0.f};

    const float steeringStrength = type == EnemyType::Session ? 6.f : 2.2f;
    velocity += (desiredVelocity - velocity) * std::min(1.f, steeringStrength * dt);

    const float speedSq = velocity.x * velocity.x + velocity.y * velocity.y;
    if (speedSq > kEnemyMaxSpeed * kEnemyMaxSpeed) {
        velocity *= kEnemyMaxSpeed / std::sqrt(speedSq);
    }

    shape.move(velocity * dt);
    sprite_.setPosition(shape.getPosition() + shape.getSize() / 2.f);

    animationTime += dt;
    hitFlashTimer = std::max(0.f, hitFlashTimer - dt);

    const float wave = std::sin(animationTime * 3.2f + animationPhase);
    const float hitStretch = hitFlashTimer > 0.f
        ? (hitFlashTimer / 0.12f) * 0.12f
        : 0.f;
    sprite_.setScale({
        baseSpriteScale.x * (1.f + wave * 0.025f + hitStretch),
        baseSpriteScale.y * (1.f - wave * 0.025f - hitStretch * 0.5f)
    });
    const bool flashFrame = hitFlashTimer > 0.f && static_cast<int>(hitFlashTimer * 80.f) % 2 == 0;
    sprite_.setColor(flashFrame ? sf::Color::White : sf::Color(255, 255, 255));
}

void Enemy::draw(sf::RenderWindow& window) const {
    if (dead)
        return;

    window.draw(sprite_);
}

EnemyManager::EnemyManager(int maxEnemies)
    : maxEnemies(maxEnemies) {
    enemies.reserve(140);
}

void EnemyManager::setPlayer(Player* playerPtr) {
    player = playerPtr;
}

void EnemyManager::setWorldSize(sf::Vector2f worldSize) {
    worldSize_ = worldSize;
}

void EnemyManager::setMaxEnemies(int count) {
    maxEnemies = std::max(0, count);
    if (static_cast<int>(enemies.capacity()) < maxEnemies)
        enemies.reserve(static_cast<std::size_t>(maxEnemies));
}

void EnemyManager::setElapsedTime(float seconds) {
    elapsedTime_ = std::max(0.f, seconds);
}

void EnemyManager::spawnEnemy() {
    if (enemies.size() >= static_cast<std::size_t>(maxEnemies))
        return;

    std::uniform_int_distribution<int> rollDist(0, 99);
    const int roll = rollDist(rng);

    int dolgChance = 0;
    if (elapsedTime_ >= 150.f)
        dolgChance = elapsedTime_ < 180.f ? 8 : 12;
    if (elapsedTime_ >= 260.f)
        dolgChance = 35;
    if (elapsedTime_ >= 540.f)
        dolgChance = 50;

    EnemyType chosenType;
    if (roll < dolgChance) {
        chosenType = EnemyType::Dolg;
    } else {
        const int cockroachChance = elapsedTime_ < 60.f ? 28 :
                                    elapsedTime_ < 260.f ? 22 :
                                    elapsedTime_ < 540.f ? 16 : 12;
        const int networkRoll = rollDist(rng) % 100;

        if (networkRoll < cockroachChance) {
            chosenType = EnemyType::Cockroach;
        } else {
            const int networkKind = rollDist(rng) % 4;
            switch (networkKind) {
                case 0: chosenType = EnemyType::Chatgpt; break;
                case 1: chosenType = EnemyType::Claude; break;
                case 2: chosenType = EnemyType::Gemini; break;
                default: chosenType = EnemyType::Deepseek; break;
            }
        }
    }

    int enhancedChance = elapsedTime_ < 60.f ? 5 :
                         elapsedTime_ < 150.f ? 12 :
                         elapsedTime_ < 260.f ? 24 :
                         elapsedTime_ < 540.f ? 42 : 58;
    enhancedChance = std::clamp(enhancedChance, 0, 75);
    const bool enhanced = rollDist(rng) < enhancedChance;

    Enemy candidate(chosenType, enhanced);
    const sf::Vector2f size = candidate.getBounds().size;
    constexpr int maxAttempts = 10;
    const float maxX = std::max(size.x, worldSize_.x - size.x * 2.f);
    const float maxY = std::max(size.y, worldSize_.y - size.y * 2.f);

    auto pickSpawnPosition = [&]() -> sf::Vector2f {
        if (player != nullptr) {
            std::uniform_real_distribution<float> angleDist(0.f, kTwoPi);
            const float radiusMin = elapsedTime_ >= 540.f ? 520.f :
                                    elapsedTime_ >= 260.f ? 620.f : 680.f;
            const float radiusMax = elapsedTime_ >= 540.f ? 760.f :
                                    elapsedTime_ >= 260.f ? 820.f : 800.f;
            std::uniform_real_distribution<float> radiusDist(radiusMin, radiusMax);
            const sf::Vector2f playerPos = player->getPosition();
            const float angle = angleDist(rng);
            const float radius = radiusDist(rng);
            return {
                std::clamp(playerPos.x + std::cos(angle) * radius, size.x, maxX),
                std::clamp(playerPos.y + std::sin(angle) * radius, size.y, maxY)
            };
        }

        std::uniform_real_distribution<float> xDist(size.x, maxX);
        std::uniform_real_distribution<float> yDist(size.y, maxY);
        return {xDist(rng), yDist(rng)};
    };

    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        candidate.setPosition(pickSpawnPosition());
        const sf::Vector2f candidateCenter = candidate.getCenter();
        bool overlaps = false;
        for (const Enemy& other : enemies) {
            if (other.isDead())
                continue;

            const float minDist = candidate.getRadius() + other.getRadius();
            const sf::Vector2f delta = other.getCenter() - candidateCenter;
            const float distSq = delta.x * delta.x + delta.y * delta.y;
            if (distSq < minDist * minDist) {
                overlaps = true;
                break;
            }
        }
        if (!overlaps)
            break;
    }

    enemies.push_back(std::move(candidate));
}

void EnemyManager::clear() {
    enemies.clear();
}

void EnemyManager::spawnSession(sf::Vector2f position) {
    clear();
    Enemy session(EnemyType::Session, false);
    session.setPosition(position);
    enemies.push_back(std::move(session));
}

bool EnemyManager::sessionTouches(const sf::FloatRect& bounds) const {
    for (const Enemy& enemy : enemies) {
        if (enemy.isDead() || enemy.getType() != EnemyType::Session)
            continue;
        if (enemy.getBounds().findIntersection(bounds).has_value())
            return true;
    }
    return false;
}

void EnemyManager::removeDead() {
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
            [](const Enemy& enemy) {
                return enemy.isDead();
            }),
        enemies.end());
}

void EnemyManager::resolveCollisions(float dt) {
    constexpr float restitution = 0.9f;
    constexpr float minShoveDeltaV = 160.f;
    constexpr float contactPushAccel = 500.f;
    constexpr int solverIterations = 8;
    constexpr float chainRestitution = 0.6f;

    // Фаза 1: толчок и упругий обмен импульсами при реальном контакте
    for (std::size_t i = 0; i < enemies.size(); ++i) {
        if (enemies[i].isDead())
            continue;

        for (std::size_t j = i + 1; j < enemies.size(); ++j) {
            PairContact contact{};
            if (!computePairContact(enemies[i], enemies[j], i, j, contact))
                continue;

            applyNormalBounceImpulse(
                enemies[i], enemies[j], contact.normal, contact.invMassSum,
                restitution, minShoveDeltaV);

            const float penetration = contact.collisionDist - contact.dist;
            const sf::Vector2f pushImpulse =
                contact.normal * (contactPushAccel * (penetration / contact.collisionDist) * dt);
            enemies[i].applyImpulse(-pushImpulse);
            enemies[j].applyImpulse(pushImpulse);
        }
    }

    // Фаза 2: итеративное радиальное разделение позиций и передача толчка по цепочке
    for (int iter = 0; iter < solverIterations; ++iter) {
        for (std::size_t i = 0; i < enemies.size(); ++i) {
            if (enemies[i].isDead())
                continue;

            for (std::size_t j = i + 1; j < enemies.size(); ++j) {
                PairContact contact{};
                if (!computePairContact(enemies[i], enemies[j], i, j, contact))
                    continue;

                const float penetration = contact.collisionDist - contact.dist;
                enemies[i].move(-contact.normal * (penetration * (contact.invMassA / contact.invMassSum)));
                enemies[j].move(contact.normal * (penetration * (contact.invMassB / contact.invMassSum)));

                applyNormalBounceImpulse(
                    enemies[i], enemies[j], contact.normal, contact.invMassSum, chainRestitution);
            }
        }
    }

    for (Enemy& enemy : enemies) {
        if (enemy.isDead())
            continue;

        const sf::FloatRect bounds = enemy.getBounds();
        const float maxBoundX = std::max(0.f, worldSize_.x - bounds.size.x);
        const float maxBoundY = std::max(0.f, worldSize_.y - bounds.size.y);
        enemy.setPosition({
            std::clamp(bounds.position.x, 0.f, maxBoundX),
            std::clamp(bounds.position.y, 0.f, maxBoundY)
        });
    }
}

void EnemyManager::update(float dt) {
    dt = std::clamp(dt, 0.f, 0.05f);

    removeDead();

    while (enemies.size() < static_cast<std::size_t>(maxEnemies)) {
        spawnEnemy();
    }

    if (player != nullptr) {
        for (auto& enemy : enemies) {
            enemy.update(dt, player->getPosition());
        }
    }

    resolveCollisions(dt);
}

void EnemyManager::draw(sf::RenderWindow& window) {
    for (auto& enemy : enemies) {
        enemy.draw(window);
    }
}

std::vector<sf::FloatRect> EnemyManager::getBounds() const {
    std::vector<sf::FloatRect> result;
    result.reserve(enemies.size());

    for (const Enemy& enemy : enemies) {
        result.push_back(enemy.getBounds());
    }

    return result;
}

bool EnemyManager::damageEnemy(std::size_t index, float amount) {
    if (index >= enemies.size())
        return false;

    const bool wasDead = enemies[index].isDead();
    sf::Vector2f knockback{};
    if (player != nullptr && enemies[index].getType() != EnemyType::Session) {
        const sf::Vector2f away = enemies[index].getCenter() - player->getPosition();
        const float distance = std::sqrt(away.x * away.x + away.y * away.y);
        if (distance > 0.0001f)
            knockback = away / distance * 190.f;
    }
    enemies[index].takeDamage(amount, knockback);

    if (wasDead || !enemies[index].isDead())
        return false;

    ++kills;
    return true;
}

int EnemyManager::countKills() {
    const int result = kills;
    kills = 0;
    return result;
}
