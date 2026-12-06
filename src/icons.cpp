#include "icons.hpp"

#include <iostream>
#include <string>
#include <utility>

namespace {
const char* iconFile(UpgradeId id) {
    switch (id) {
        case UpgradeId::Sword: return "sword_icon.png";
        case UpgradeId::Staff: return "staff_icon.png";
        case UpgradeId::Aura: return "aura_icon.png";
        case UpgradeId::Dvd: return "dvd_logo.png";
        case UpgradeId::Orbit: return "orbit_icon.png";
        case UpgradeId::SpeedTome: return "speed.png";
        case UpgradeId::HealthTome: return "health.png";
        case UpgradeId::AttackSpeedTome: return "attack_speed.png";
        case UpgradeId::SizeTome: return "size_up.png";
        case UpgradeId::RegenTome: return "regen.png";
        case UpgradeId::ProjectileSpeedTome: return "projectile_speed.png";
    }
    return "";
}

constexpr UpgradeId allIds[] = {
    UpgradeId::Sword, UpgradeId::Staff, UpgradeId::Aura, UpgradeId::Dvd, UpgradeId::Orbit,
    UpgradeId::SpeedTome, UpgradeId::HealthTome, UpgradeId::AttackSpeedTome,
    UpgradeId::SizeTome, UpgradeId::RegenTome, UpgradeId::ProjectileSpeedTome
};
}

Icons::Icons() {
    for (UpgradeId id : allIds) {
        sf::Texture texture;

        if (!texture.loadFromFile(std::string(ASSETS_DIR) + "icons/" + iconFile(id))) {
            std::cerr << "Не удалось загрузить assets/icons/" << iconFile(id) << "\n";
            continue;
        }

        texture.setSmooth(true);
        textures_.emplace(id, std::move(texture));
    }
}

void Icons::draw(sf::RenderWindow& window, UpgradeId id, sf::Vector2f position, float size) const {
    const auto it = textures_.find(id);

    if (it == textures_.end()) {
        // Нет файла иконки: серый квадрат
        sf::RectangleShape box({size, size});
        box.setPosition(position);
        box.setFillColor(sf::Color(90, 90, 90));
        window.draw(box);
        return;
    }

    // Спрайт создаётся уже после загрузки текстуры, поэтому область показа верная
    sf::Sprite sprite(it->second);
    const float scale = size / static_cast<float>(it->second.getSize().x);
    sprite.setScale({scale, scale});
    sprite.setPosition(position);
    window.draw(sprite);
}