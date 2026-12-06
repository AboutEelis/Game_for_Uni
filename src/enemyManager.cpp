#include "enemyManager.hpp"

#include <algorithm>
#include <cmath>
#include <random>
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
        case EnemyType::Runner:
            return {18.f, sf::Color(255, 190, 40), 95.f, 30, 18.f, 0.6f, 9.75f};
        case EnemyType::Tank:
            return {34.f, sf::Color(130, 45, 180), 32.f, 20, 110.f, 3.0f, 17.75f};
        case EnemyType::Swarm:
            return {15.f, sf::Color(60, 210, 170), 70.f, 25, 12.f, 0.45f, 8.25f};
        case EnemyType::Normal:
        default:
            return {24.f, sf::Color(220, 50, 50), 50.f, 40, 35.f, 1.0f, 12.75f};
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

Enemy::Enemy(EnemyType enemyType)
    : type(enemyType),
      velocity{0.f, 0.f},
      speed(0.f),
      mass(1.f),
      collisionRadius(12.75f),
      health(35.f),
      dead(false) {
    const EnemyConfig cfg = configForType(enemyType);
    speed = cfg.baseSpeed + static_cast<float>(rng() % static_cast<unsigned int>(cfg.speedVariance));
    mass = cfg.mass;
    collisionRadius = cfg.radius;
    health = cfg.health;

    shape.setSize({cfg.size, cfg.size});
    shape.setFillColor(cfg.color);
    shape.setOutlineThickness(-2.f);
    shape.setOutlineColor(sf::Color(25, 25, 25));
    shape.setPosition({
        static_cast<float>(rng() % 700 + 40),
        static_cast<float>(rng() % 500 + 40)
    });
}

bool Enemy::isDead() const {
    return dead;
}

void Enemy::takeDamage(float amount) {
    health -= amount;

    if (health <= 0.f) {
        dead = true;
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
}

void Enemy::setPosition(sf::Vector2f position) {
    shape.setPosition(position);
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

    constexpr float steeringStrength = 2.2f;
    velocity += (desiredVelocity - velocity) * std::min(1.f, steeringStrength * dt);

    const float speedSq = velocity.x * velocity.x + velocity.y * velocity.y;
    if (speedSq > kEnemyMaxSpeed * kEnemyMaxSpeed) {
        velocity *= kEnemyMaxSpeed / std::sqrt(speedSq);
    }

    shape.move(velocity * dt);
}

void Enemy::draw(sf::RenderWindow& window) const {
    if (dead)
        return;

    window.draw(shape);
}

EnemyManager::EnemyManager(int maxEnemies)
    : maxEnemies(maxEnemies) {}

void EnemyManager::setPlayer(Player* playerPtr) {
    player = playerPtr;
}

void EnemyManager::setWorldSize(sf::Vector2f worldSize) {
    worldSize_ = worldSize;
}

void EnemyManager::setMaxEnemies(int count) {
    maxEnemies = std::max(0, count);
}

void EnemyManager::setElapsedTime(float seconds) {
    elapsedTime_ = std::max(0.f, seconds);
}

void EnemyManager::spawnEnemy() {
    if (enemies.size() >= static_cast<std::size_t>(maxEnemies))
        return;

    std::uniform_int_distribution<int> rollDist(0, 99);
    const int roll = rollDist(rng);
    EnemyType chosenType = EnemyType::Normal;
    if (elapsedTime_ < 60.f) {
        if (roll < 50)
            chosenType = EnemyType::Normal;
        else if (roll < 75)
            chosenType = EnemyType::Runner;
        else if (roll < 90)
            chosenType = EnemyType::Swarm;
        else
            chosenType = EnemyType::Tank;
    } else if (elapsedTime_ < 120.f) {
        if (roll < 35)
            chosenType = EnemyType::Normal;
        else if (roll < 60)
            chosenType = EnemyType::Runner;
        else if (roll < 80)
            chosenType = EnemyType::Swarm;
        else
            chosenType = EnemyType::Tank;
    } else {
        if (roll < 25)
            chosenType = EnemyType::Normal;
        else if (roll < 50)
            chosenType = EnemyType::Runner;
        else if (roll < 75)
            chosenType = EnemyType::Swarm;
        else
            chosenType = EnemyType::Tank;
    }

    Enemy candidate(chosenType);
    const sf::Vector2f size = candidate.getBounds().size;
    constexpr int maxAttempts = 10;
    const float maxX = std::max(size.x, worldSize_.x - size.x * 2.f);
    const float maxY = std::max(size.y, worldSize_.y - size.y * 2.f);

    auto pickSpawnPosition = [&]() -> sf::Vector2f {
        if (player != nullptr) {
            std::uniform_real_distribution<float> angleDist(0.f, kTwoPi);
            std::uniform_real_distribution<float> radiusDist(680.f, 800.f);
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

void EnemyManager::damageEnemy(std::size_t index, float amount) {
    if (index >= enemies.size())
        return;

    const bool wasDead = enemies[index].isDead();
    enemies[index].takeDamage(amount);

    if (!wasDead && enemies[index].isDead())
        ++kills;
}

int EnemyManager::countKills() {
    const int result = kills;
    kills = 0;
    return result;
}
