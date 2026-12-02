#include "Base.h"
#include "Unit.h"
#include "UnitFactory.h"
#include "GameField.h"
#include "TerrainMap.h"
#include <iostream>
#include <stdexcept>

Base::Base(int id, const Health& health, int maxUnits, int defenseLevel, int resources,
    GameField& field, const TerrainMap* map)
    : id_(id), health_(health), maxUnits_(maxUnits), defenseLevel_(defenseLevel),
    resources_(resources), field_(field), map_(map) {
}

Base::~Base() {
    for (auto& kv : units_)
        if (kv.second) kv.second->unsubscribe(this);
    units_.clear();
}

Unit* Base::createUnit(const UnitFactory& factory, UnitType type, int x, int y) {
    // Проверки ДО создания — исключают частичную регистрацию
    if (static_cast<int>(units_.size()) >= maxUnits_)
        throw std::length_error("База: достигнут лимит юнитов");
    if (!field_.inBounds(x, y))
        throw std::out_of_range("База: позиция вне поля");
    if (field_.getUnit(x, y))
        throw std::invalid_argument("База: клетка занята");

    auto u = factory.createUnit(type, x, y);
    Unit* raw = u.get();
    field_.addUnit(std::move(u));            // при исключении unique_ptr освободится

    raw->setOwner(this);
    raw->subscribe(this);
    units_[raw->getId()] = raw;
    raw->emitCreated();
    return raw;
}

bool Base::removeUnit(int unitId) {
    auto it = units_.find(unitId);
    if (it == units_.end()) return false;

    Unit* u = it->second;
    int x = u->getX(), y = u->getY();

    units_.erase(it);             // снимаем учёт ДО разрушения юнита
    u->unsubscribe(this);         // отписываемся, чтобы не ловить событие от собственного удаления
    field_.removeUnit(x, y);      // здесь unique_ptr уничтожает юнита
    return true;
}

void Base::onUnitEvent(const UnitEvent& e) {
    switch (e.type) {
    case UnitEventType::Created:
        break;  // база уже добавила в units_ сама
    case UnitEventType::Damaged:
        std::cout << "[База " << id_ << "] юнит " << e.unitId
            << " получил урон " << e.damage << "\n";
        break;
    case UnitEventType::Destroyed: {
        auto it = units_.find(e.unitId);
        if (it != units_.end()) {
            units_.erase(it);
            std::cout << "[База " << id_ << "] юнит " << e.unitId
                << " уничтожен; активно = " << units_.size()
                << "/" << maxUnits_ << "\n";
        }
        break;
    }
    }
}