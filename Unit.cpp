#include "Unit.h"
#include <atomic>
#include <cstdlib>

static std::atomic<int>         g_nextId{ 1 };
static std::atomic<std::size_t> g_tick{ 0 };

int Unit::nextId() { return g_nextId.fetch_add(1); }

Unit::Unit(const Health& health, const Armor& armor, const Attack& attack,
    int x, int y, int speed, int range)
    : id_(nextId()), health_(health), armor_(armor), attack_(attack),
    x_(x), y_(y), speed_(speed), range_(range) {
}

Unit::Unit(const Unit& other)
    : id_(nextId()), health_(other.health_), armor_(other.armor_), attack_(other.attack_),
    x_(other.x_), y_(other.y_), speed_(other.speed_), range_(other.range_),
    attackBonus_(other.attackBonus_), armorBonus_(other.armorBonus_),
    speedBonus_(other.speedBonus_),
    deathNotified_(other.deathNotified_), owner_(nullptr) {
    
}

Unit::~Unit() {
    if (!deathNotified_) emitDied();
}

bool Unit::move(int dx, int dy, int fieldWidth, int fieldHeight) {
    if (std::abs(dx) > speed_ || std::abs(dy) > speed_) return false;
    int nx = x_ + dx, ny = y_ + dy;
    if (nx < 0 || ny < 0 || nx >= fieldWidth || ny >= fieldHeight) return false;
    x_ = nx; y_ = ny;
    return true;
}

int Unit::attackUnit(Unit& target, int bonusArmorFromTerrain) const {
    Armor  effArmor(target.effectiveArmor() + bonusArmorFromTerrain);
    Attack effAttack(effectiveAttack());
    int dmg = effAttack.calculateDamage(effArmor);
    return target.takeDamage(dmg);
}

int Unit::takeDamage(int rawDamage) {
    int before = health_.value();
    health_.decrease(rawDamage);
    int actual = before - health_.value();
    if (actual > 0) emitDamaged(actual);
    if (health_.isZero() && !deathNotified_) emitDied();
    return actual;
}

void Unit::emitCreated() {
    notify({ UnitEventType::Created, id_, 0, g_tick.fetch_add(1) });
}
void Unit::emitDamaged(int dmg) {
    notify({ UnitEventType::Damaged, id_, dmg, g_tick.fetch_add(1) });
}
void Unit::emitDied() {
    if (deathNotified_) return;
    deathNotified_ = true;
    notify({ UnitEventType::Destroyed, id_, 0, g_tick.fetch_add(1) });
}