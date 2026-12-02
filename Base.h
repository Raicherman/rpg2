#pragma once
#include <unordered_map>
#include "Health.h"
#include "UnitEvent.h"
#include "UnitType.h"

class Unit;
class UnitFactory;
class GameField;
class TerrainMap;

class Base : public IObserver {
public:
    Base(int id, const Health& health, int maxUnits, int defenseLevel, int resources,
        GameField& field, const TerrainMap* map = nullptr);
    ~Base() override;

    int id() const { return id_; }
    int resources() const { return resources_; }
    void addResources(int n) { resources_ += n; }
    int defenseLevel() const { return defenseLevel_; }
    int unitCount() const { return static_cast<int>(units_.size()); }
    int maxUnits()  const { return maxUnits_; }
    const Health& health() const { return health_; }

    Unit* createUnit(const UnitFactory& factory, UnitType type, int x, int y);
    bool  removeUnit(int unitId);

    void onUnitEvent(const UnitEvent& e) override;

private:
    int id_;
    Health health_;
    int maxUnits_;
    int defenseLevel_;
    int resources_;
    GameField& field_;
    const TerrainMap* map_;
    std::unordered_map<int, Unit*> units_;
};
