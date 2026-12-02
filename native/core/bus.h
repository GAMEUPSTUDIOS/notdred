#pragma once
#include "ship.h"
// The zone bus (server/zone-bus.cjs): one shared world per zone (a Zone), every ship's hull in the world of the zone it
// is in, and the order of a server tick — every room ticks, then the bus reads each ship's exterior, moves hulls between
// worlds, hands over thrust, steps each world and gives every ship back its pose. Stage 7 ports the movement; mission
// schedule, regeneration, wars and events follow with the room orchestration (stage 8).
namespace nd {
struct ZoneRecord{std::string id;double seed=0;std::vector<std::string> mined;std::unordered_set<std::string> minedSet;int total=0;double regenIn=NAN,resetIn=NAN;};
struct Room{std::string id,name;Ship* game=nullptr;};
struct Bus{
 OMap<std::string,ZoneRecord> zones;
 OMap<std::string,std::unique_ptr<Zone>> sims;
 MissionState mission;double clock=0;long tickNo=0;
 std::vector<Room> lastRooms;
 Bus();
 ZoneRecord fresh(const std::string& id,double seed);
 ZoneRecord* zone(const std::string& id);
 Zone& sim(const std::string& id);
 Zone* simOf(const std::string& roomId);
 std::vector<OtherShip> occupiedByShips(const Room& self,const std::string& zone);
 void hook(Room& r);        // what hooksFor gives a room: the other ships, and its zone's world
 Room* roomById(const std::string& id);
 void wire(Zone& s);
 void step(std::vector<Room>& rooms,double dt);
};
}
