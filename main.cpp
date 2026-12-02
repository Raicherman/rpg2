#include <iostream>
#include <memory>
#include "GameField.h"
#include "TerrainMap.h"
#include "Base.h"
#include "InfantryFactory.h"
#include "ArcherFactory.h"
#include "CavalryFactory.h"
#ifdef _WIN32
#  define NOMINMAX
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

static void printUnits(const GameField& f) {
    for (const auto& u : f)
        std::cout << "  " << u.getSymbol() << " " << toString(u.getType())
        << " id=" << u.getId()
        << " (" << u.getX() << "," << u.getY() << ")"
        << " ХП=" << u.getHealth().value() << "/" << u.getHealth().max()
        << " БР=" << u.effectiveArmor()
        << " АТК=" << u.effectiveAttack()
        << " СКР=" << u.effectiveSpeed() << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    InfantryFactory inf;
    ArcherFactory   arc;
    CavalryFactory  cav;

    
    std::cout << "=== Сценарий 1: создание юнитов базой через фабрики ===\n";
    
    GameField field(10, 8, 10);
    TerrainMap map(10, 8, /*log=*/nullptr);
    field.setTerrainMap(&map);

    Base base(1, Health(200), 5, 2, 100, field, &map);

    Unit* s = base.createUnit(inf, UnitType::Swordsman, 1, 1);
    Unit* a = base.createUnit(arc, UnitType::LightArcher, 3, 3);
    Unit* c = base.createUnit(cav, UnitType::Cataphract, 5, 5);
    (void)s;
    std::cout << "Юнитов в базе = " << base.unitCount() << "/" << base.maxUnits() << "\n";
    printUnits(field);

    std::cout << "\n-- Проверка лимита:\n";
    base.createUnit(inf, UnitType::Spearman, 6, 6);
    base.createUnit(inf, UnitType::Swordsman, 7, 7);
    try { base.createUnit(inf, UnitType::Spearman, 8, 7); }
    catch (const std::exception& e) { std::cout << "  " << e.what() << "\n"; }

    std::cout << "\n-- Проверка занятой клетки:\n";
    try { base.createUnit(inf, UnitType::Spearman, 1, 1); }
    catch (const std::exception& e) { std::cout << "  " << e.what() << "\n"; }

   
    std::cout << "\n=== Сценарий 2: ландшафт + TerrainProxy ===\n";
    
    map.fill(0, 0, 3, 3, TerrainType::Forest);
    map.fill(4, 0, 6, 3, TerrainType::Swamp);
    map.fill(7, 0, 9, 3, TerrainType::Mountains);
    map.render(std::cout);

    // Cavalry tries to enter Forest
    int cx = c->getX(), cy = c->getY();
    bool ok = field.moveUnit(cx, cy, -1, -1);
    std::cout << "Cavalry -> Лес: " << (ok ? "УСПЕХ" : "ЗАБЛОКИРОВАНО")
        << "  поз=(" << c->getX() << "," << c->getY() << ")\n";

    // Infantry enters Forest
    Unit* foot = s;
    ok = field.moveUnit(foot->getX(), foot->getY(), 1, 1);
    std::cout << "Пехота -> Лес: " << (ok ? "УСПЕХ" : "ЗАБЛОКИРОВАНО")
        << "  поз=(" << foot->getX() << "," << foot->getY() << ")\n";

    // Archer enters Mountains
    ok = field.moveUnit(a->getX(), a->getY(), 4, -3);
    std::cout << "Лучник -> Горы: " << (ok ? "УСПЕХ" : "ЗАБЛОКИРОВАНО") << "\n";

    // Infantry -> Mountains
    ok = field.moveUnit(foot->getX(), foot->getY(), 3, -1);
    std::cout << "Пехота -> Горы: " << (ok ? "УСПЕХ" : "ЗАБЛОКИРОВАНО")
        << "  поз=(" << foot->getX() << "," << foot->getY() << ")\n";

    // Proxy с логированием
    std::cout << "\n-- Логи Proxy:\n";
    TerrainMap loggedMap(10, 8, &std::cout);
    loggedMap.fill(0, 0, 9, 7, TerrainType::Swamp);
    GameField loggedField(10, 8, 4);
    loggedField.setTerrainMap(&loggedMap);
    loggedField.addUnit(inf, UnitType::Swordsman, 2, 2);
    loggedField.moveUnit(2, 2, 1, 0);

    
    std::cout << "\n=== Сценарий 3: нейтральные объекты + Стратегия ===\n";
    
    map.placeObject(0, 7, std::make_unique<TreasureChest>());
    map.placeObject(2, 6, std::make_unique<Trap>());
    map.placeObject(4, 6, std::make_unique<Altar>());
    map.placeObject(6, 6, std::make_unique<EnergySource>());

    std::cout << "-- Сундук:\n";
    int resBefore = base.resources();
    map.objectAt(0, 7)->interact(*s);
    std::cout << "  ресурсы: " << resBefore << " -> " << base.resources() << "\n";
    map.objectAt(0, 7)->interact(*s); // повторный — пусто

    std::cout << "-- Ловушка:\n";
    int hpBefore = s->getHealth().value();
    map.objectAt(2, 6)->interact(*s);
    std::cout << "  ХП: " << hpBefore << " -> " << s->getHealth().value() << "\n";
    map.objectAt(2, 6)->interact(*s); // повторно тот же юнит — ничего

    std::cout << "-- Алтарь (стратегия по категории):\n";
    int atk0 = s->effectiveAttack(), arm0 = a->effectiveArmor(), spd0 = c->effectiveSpeed();
    map.objectAt(4, 6)->interact(*s);  // Infantry  -> +attack
    map.objectAt(4, 6)->interact(*a);  // Archer    -> +armor
    map.objectAt(4, 6)->interact(*c);  // Cavalry   -> +speed
    std::cout << "  Пехота атака " << atk0 << " -> " << s->effectiveAttack() << "\n";
    std::cout << "  Лучник броня  " << arm0 << " -> " << a->effectiveArmor() << "\n";
    std::cout << "  Конница скорость  " << spd0 << " -> " << c->effectiveSpeed() << "\n";

    std::cout << "-- Источник энергии:\n";
    s->takeDamage(30);
    int hp2 = s->getHealth().value();
    map.objectAt(6, 6)->interact(*s);
    std::cout << "  ХП: " << hp2 << " -> " << s->getHealth().value() << "\n";

    
    std::cout << "\n=== Сценарий 4: наблюдатель + гибель ===\n";
    
    GameField f2(8, 6, 5);
    TerrainMap m2(8, 6);
    f2.setTerrainMap(&m2);
    Base b2(2, Health(100), 3, 1, 0, f2, &m2);

    Unit* killer = b2.createUnit(inf, UnitType::Swordsman, 1, 1);
    Unit* victim = b2.createUnit(arc, UnitType::LightArcher, 3, 1);
    std::cout << "До боя: юнитов в базе = " << b2.unitCount() << "\n";

    int victimX = victim->getX(), victimY = victim->getY();
    int hits = 0;
    while (victim->isAlive()) {
        f2.attackUnit(killer->getX(), killer->getY(), victimX, victimY);
        ++hits;
        if (hits > 20) break;
    }
    std::cout << "Убит за " << hits << " ударов. Юнитов в базе = " << b2.unitCount() << "\n";

    // Удаляем мёртвого из поля
    f2.removeUnit(victimX, victimY);
    std::cout << "После удаления с поля: юнитов в базе = " << b2.unitCount() << "\n";

    // Явное удаление живого через Base
    std::cout << "-- removeUnit через Base (живой):\n";
    int kid = killer->getId();
    b2.removeUnit(kid);
    std::cout << "После Base::removeUnit: юнитов в базе = " << b2.unitCount() << "\n";

    std::cout << "\n=== Сценарий 5: копия поля независима ===\n";
    
    GameField orig(6, 6, 4);
    orig.addUnit(inf, UnitType::Swordsman, 1, 1);
    orig.addUnit(arc, UnitType::LightArcher, 3, 3);

    GameField copy = orig;
    copy.getUnit(std::size_t(0)).getHealth().decrease(40);
    copy.moveUnit(3, 3, 1, 0);

    std::cout << "Оригинал:\n"; printUnits(orig);
    std::cout << "Копия:\n";     printUnits(copy);

    return 0;
}