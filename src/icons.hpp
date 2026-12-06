#pragma once

#include <SFML/Graphics.hpp>
#include <map>

#include "progression.hpp"

class Icons {
public:
    Icons();

    // Рисует иконку квадратом size x size, левый верхний угол в position
    void draw(sf::RenderWindow& window, UpgradeId id, sf::Vector2f position, float size) const;

private:
    std::map<UpgradeId, sf::Texture> textures_;
};