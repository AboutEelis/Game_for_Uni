#pragma once

#include <algorithm>
#include <array>
#include <random>
#include <vector>

enum class UpgradeId {
    // оружие
    Sword, Staff, Aura, Dvd, Orbit,
    // тома
    SpeedTome, HealthTome, AttackSpeedTome,
    SizeTome, RegenTome, ProjectileSpeedTome
};

enum class UpgradeKind { Weapon, Tome };

struct Upgrade {
    UpgradeId id;
    const char* name;
    UpgradeKind kind;
    bool unlocked;
    int level;
    int maxLevel;
};

class Progression {
public:
    static constexpr int maxSlots = 4;  // на оружие и отдельно на тома
    const std::vector<UpgradeId>& ownedItems(UpgradeKind kind) const {
        return kind == UpgradeKind::Weapon ? ownedWeapons_ : ownedTomes_;
    }

    Progression()
        : upgrades_{{
            {UpgradeId::Sword,  "Меч",            UpgradeKind::Weapon, true,  1, 8},
            {UpgradeId::Staff,  "Посох",          UpgradeKind::Weapon, false, 0, 8},
            {UpgradeId::Aura,   "Аура",           UpgradeKind::Weapon, false, 0, 8},
            {UpgradeId::Dvd,    "DVD-логотип",    UpgradeKind::Weapon, false, 0, 8},
            {UpgradeId::Orbit,  "Орбита",         UpgradeKind::Weapon, false, 0, 8},
            {UpgradeId::SpeedTome,      "Том скорости",     UpgradeKind::Tome, false, 0, 8},
            {UpgradeId::HealthTome,     "Том здоровья",     UpgradeKind::Tome, false, 0, 8},
            {UpgradeId::AttackSpeedTome,"Том ловкости",     UpgradeKind::Tome, false, 0, 8},
            {UpgradeId::SizeTome,       "Том размера",      UpgradeKind::Tome, false, 0, 8},
            {UpgradeId::RegenTome,      "Том регенерации",  UpgradeKind::Tome, false, 0, 8},
            {UpgradeId::ProjectileSpeedTome, "Том снарядов", UpgradeKind::Tome, false, 0, 8}
        }} {}

    void gainXp(int amount) {
        xp_ += amount;

        while (xp_ >= xpRequired()) {
            xp_ -= xpRequired();
            ++playerLevel_;
            ++pendingChoices_;
        }
    }

    bool hasPendingChoice() const {
        return pendingChoices_ > 0;
    }

    int playerLevel() const { return playerLevel_; }
    int xp() const { return xp_; }
    int xpRequired() const { return 10 + (playerLevel_ - 1) * 5; }

    // Сколько слотов этого типа уже занято (понадобится для панели предметов)
    int slotsUsed(UpgradeKind kind) const {
        int count = 0;
        for (const auto& upgrade : upgrades_) {
            if (upgrade.kind == kind && upgrade.unlocked)
                ++count;
        }
        return count;
    }

    std::vector<UpgradeId> makeChoices() {
        std::vector<UpgradeId> available;

        for (const auto& upgrade : upgrades_) {
            if (upgrade.unlocked) {
                // Уже есть: предлагаем прокачку, пока не максимум
                if (upgrade.level < upgrade.maxLevel)
                    available.push_back(upgrade.id);
            } else if (slotsUsed(upgrade.kind) < maxSlots) {
                // Нового предлагаем, только если есть свободный слот
                available.push_back(upgrade.id);
            }
        }

        std::shuffle(available.begin(), available.end(), random_);
        if (available.size() > 3)
            available.resize(3);

        return available;
    }

    bool choose(UpgradeId id) {
        if (!hasPendingChoice())
            return false;

        for (auto& upgrade : upgrades_) {
            if (upgrade.id != id)
                continue;

            if (!upgrade.unlocked) {
                if (slotsUsed(upgrade.kind) >= maxSlots)
                    return false;

                upgrade.unlocked = true;
                upgrade.level = 1;
                if (upgrade.kind == UpgradeKind::Weapon)
                    ownedWeapons_.push_back(upgrade.id);
                else
                    ownedTomes_.push_back(upgrade.id);
            } else if (upgrade.level < upgrade.maxLevel) {
                ++upgrade.level;
            } else {
                return false;
            }

            --pendingChoices_;
            return true;
        }

        return false;
    }

    int itemLevel(UpgradeId id) const {
        for (const auto& upgrade : upgrades_) {
            if (upgrade.id == id)
                return upgrade.level;
        }
        return 0;
    }

    const char* nameOf(UpgradeId id) const {
        for (const auto& upgrade : upgrades_) {
            if (upgrade.id == id)
                return upgrade.name;
        }
        return "";
    }

    void consumeChoice() {
        if (pendingChoices_ > 0)
            --pendingChoices_;
    }

private:
    std::array<Upgrade, 11> upgrades_;
    std::vector<UpgradeId> ownedWeapons_{UpgradeId::Sword};
    std::vector<UpgradeId> ownedTomes_;
    int playerLevel_ = 1;
    int xp_ = 0;
    int pendingChoices_ = 0;
    std::mt19937 random_{std::random_device{}()};
};