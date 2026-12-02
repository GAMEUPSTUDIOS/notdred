#pragma once
#include "data.h"
// Small rules from era.js, ported one for one (same names, same results).
namespace nd {
const J& zoneDef(const std::string& id);
bool isCombatZone(const std::string& id);
struct Half{double w,h;};
Half zoneHalf(const std::string& id);
int shipExpansions(const Bounds& b);
int shipMaxHP(const Bounds& b);
int shipSize(const Bounds& b);
double pvpMultiplierFor(double size,const std::string& id);
const J& turretDef(bool starterRC,const std::string& kind);
double turretReload(bool starterRC,const std::string& kind,const std::string& ammoType);
int turretCapacity(bool starterRC,const std::string& kind);
int itemMaxHp(const std::string& type);
bool isAmmo(const std::string& type);
// null when the item can't be crafted; otherwise ingredient → amount (iron first, as in JavaScript).
J recipeNeeds(const std::string& type);
std::string cleanShipName(const std::string& name);
// game.js cleanColor: '#rrggbb' (lower case) or "" when it isn't a colour.
std::string cleanColor(const std::string& c);
// JavaScript string helpers on UTF-16 code units, so lengths and slices match the page and the old server.
std::u16string toU16(const std::string& s);
std::string fromU16(const std::u16string& s);
bool jsSpace(char16_t c);
// String(number) as JavaScript writes it (shortest round-trip digits, its rules for exponents), so keys built from
// numbers ("x,y") match.
std::string jsNum(double v);
// +v.toFixed(digits) (|v| < 1e21): rounded on the exact decimal value, halves away from zero as JavaScript does (the C
// library rounds exact halves to even); -0 comes back as 0, as JSON.stringify writes it.
double jsFixed(double v,int digits);
// JSON.stringify(v): keys in order, numbers as JavaScript writes them, non-finite numbers as null. round: the rooms'
// A discarded value stands for JavaScript's undefined: an object key holding it is left out (and keeps its place, should
// it be set again), an array entry is written null. roundReplacer (non-integers to the nearest thousandth, Math.round(v*1000)/1000).
std::string jsJSON(const J& v,bool round=false);
// ZONES[id]?.mission is truthy
inline bool zoneIsMission(const std::string& id){const J& d=zoneDef(id);if(!d.contains("mission"))return false;const J& m=d["mission"];return !(m.is_null()||(m.is_boolean()&&!m.get<bool>())||(m.is_number()&&m.get<double>()==0)||(m.is_string()&&m.get<std::string>().empty()));}
inline J jsUndefined(){return J(J::value_t::discarded);}
inline J jsPlain(const J& v){return J::parse(jsJSON(v));}   // JSON.parse(JSON.stringify(v))
void jsJSONTo(std::string& out,const J& v,bool round=false);
}
