'use strict';
/*
 * Build definition: which version of drednot.io (then "Deep Space Airships") this clone targets.
 *
 * TARGET: Version ℵ30, 5 Sept 2019 — the update that added flux crystals.
 *
 * Sources (all on drednot.io/changelog.html unless noted):
 *   ℵ15 (6 May 2019)   added zone "Sparrow" with new contact-damage bot variants, and a new Freeport.
 *   ℵ25 (1 Aug 2019)   two green bots in Sparrow at a time; zones regenerate after most rock is gone,
 *                      with a visible 10-minute countdown and a new seed every time.
 *   ℵ25+ (4 Aug 2019)  zones also regenerate once the empty tiles grow by 5% of all the map's tiles.
 *   ℵ28 (22 Aug 2019)  PvP re-enabled in both Finch zones; combat ratings (ℵ27++) limit ships above 2500 there.
 *   ℵ30 (5 Sep 2019)   flux crystals added; they replace the hand-pusher drop from green bots.
 *                      Stationary pushers added; hand-held pushers become craftable — both use flux.
 *   ℵ47 (8 Sep 2020)   "the zone network was changed so that Sparrow does not sit between both Finch
 *                      zones" — so in 2019 it did.
 *   Help page (2019-era text): "fly over [a portal] and press Q. You will be teleported to a random
 *                      position in the linked zone."
 *   Community wiki: Finch II portals lead to Sparrow I and Freeport II; Freeport III is linked to
 *                      Sparrow; Finch I has diamond tiles at 1/3 of Sparrow's rate.
 *
 * Anything marked PLACEHOLDER has no published 2019 number. It is here so the zone plays; tune freely.
 * Everything in this file is data: game code asks zoneDef(zone) instead of comparing zone names.
 */
const BUILD = {id: 'aleph30', label: 'ℵ30', date: '2019-09-05'};

// START_ZONE is the fallback zone. New ships spawn in a random spawn zone (ℵ17: "Destroyed ships will now respawn in a
// random spawn Zone (either Finch I or Finch II)"; ℵ33+ fixed ships spawning in Sparrow).
const START_ZONE = 'freeport';
const SPAWN_ZONES = ['finch', 'finch2'];

// 'random' follows the 2019 Help page. 'entry' puts the ship on the zone's first portal instead.
const PORTAL_ARRIVAL = 'random';
const PORTAL_RANGE = 12;

// Combat-zone portals are placed by the generator from the zone seed (portalsTo, in order).
// The first one always sits on the entry cavern at (0,0). Safe zones list fixed positions.
// Combat and mission zones fit the biggest ships (80×80, SHIP_LIMITS): caves are generated ZONE_SCALE times bigger
// than the 2019 maps (the same caverns, sampled finer, so edges stay 4 m rock tiles), and every reachable open space
// fits a SHIP_CLEARANCE footprint (cells either side of centre: 10 → 21 cells = 84 m). Canary's open ring is 24 cells;
// The Pits and Canary use MISSION_SCALE (below). Bot counts doubled for the larger caves.
const ZONE_SCALE = 3, SHIP_CLEARANCE = [10, 10];
// Mission zones are built twice as big again (MISSION_SCALE), so several 80×80 ships can fight in them at once: The
// Pits' hall is 336 m tall and its holes 144–240 m wide; Canary's open ring is 256 m (three of the biggest ships side
// by side) around a 400 m square of rock.
const MISSION_SCALE = 6;
const ZONES = {
  // Freeports: a square harbour with cut corners and four I-shaped piers (see freeportLayout in zones.js), big enough
  // for several 80×80 battleships to berth; the portal to the combat zone sits in the open water in the middle.
  freeport: {id: 'freeport', name: 'Freeport I', kind: 'safe', pvp: null, half: {w: 220, h: 220},
    blurb: 'Safe Zone. Weapons Disabled.', bg: '#4b4b4b', shotGravity: 0, bots: {},
    portals: [{to: 'finch', x: 0, y: -28}]},
  freeport2: {id: 'freeport2', name: 'Freeport II', kind: 'safe', pvp: null, half: {w: 220, h: 220},
    blurb: 'Safe Zone. Weapons Disabled.', bg: '#4b4b4b', shotGravity: 0, bots: {},
    portals: [{to: 'finch2', x: 0, y: -28}]},
  freeport3: {id: 'freeport3', name: 'Freeport III', kind: 'safe', pvp: null, half: {w: 220, h: 220},
    blurb: 'Safe Zone. Weapons Disabled.', bg: '#4b4b4b', shotGravity: 0, bots: {},
    portals: [{to: 'sparrow', x: 0, y: -28}]},
  // Finch I has no PvP — the owner's choice for new players (as from ℵ15, "Disabled PvP damage in 'Finch' zones", until
  // ℵ28 re-enabled it). Only bots hurt ships here. Finch II keeps ℵ28's PvP; ships rated over 2500 are slowed there.
  finch: {id: 'finch', name: 'Finch I', kind: 'combat', pvp: null,
    blurb: 'PvP Disabled.', bg: '#447477', shotGravity: 10,
    // width/height/threshold/salt 117/67/.59/0 reproduce the original single Finch map exactly.
    gen: {width: 117, height: 67, threshold: .59, salt: 0, oreChance: .03, scale: ZONE_SCALE, clear: SHIP_CLEARANCE},
    bots: {red: 40}, portalsTo: ['freeport', 'sparrow']},
  finch2: {id: 'finch2', name: 'Finch II', kind: 'combat', pvp: {},
    blurb: 'PvP Enabled.', bg: '#3f6676', shotGravity: 10,
    gen: {width: 125, height: 71, threshold: .57, salt: 7919, oreChance: .03, scale: ZONE_SCALE, clear: SHIP_CLEARANCE},   // PLACEHOLDER size/ore
    bots: {red: 60}, portalsTo: ['freeport2', 'sparrow']},                                     // PLACEHOLDER count
  sparrow: {id: 'sparrow', name: 'Sparrow I', kind: 'combat', pvp: {},
    blurb: 'PvP Enabled.', bg: '#5b4d5f', shotGravity: 10,
    gen: {width: 133, height: 77, threshold: .565, salt: 15485863, oreChance: .09, scale: ZONE_SCALE, clear: SHIP_CLEARANCE}, // 3× Finch I ore (wiki)
    bots: {red: 24, blue: 28, green: 2}, portalsTo: ['finch', 'finch2', 'freeport3']}, // green: "Only two will spawn at a time" (ℵ25)
  // Mission zones (ℵ33, 8 Oct 2019: "a mission system which starts a new mission zone every 45 minutes",
  // "converted the pits to a mission zone", "added Canary, a mission zone dedicated to mining"). They are only
  // reachable while their mission runs: a gold portal opens in Sparrow I. The Pits keep their ℵ25
  // treasure rules ("a single layer of treasure blocks (5-6 per pit)" — 5 in each of the three pits — and "a new
  // treasure block will spawn every 5 minutes") and ℵ32's extra portals. Sizes/bots are PLACEHOLDERS.
  pits: {id: 'pits', name: 'The Pits', kind: 'combat', mission: true, pvp: {},
    blurb: 'Mission. PvP Enabled.', bg: '#3a2c27', shotGravity: 10, tiles: 'pits', arrival: 'entry',
    // A pit, not caves: a hazard-walled hall over three boulder-choked holes that fan out from the buried treasure.
    // Yank ammo pulls boulders out of the holes; punch shoves them away so you can shoot your way back up.
    gen: {layout: 'pit', width: 61, height: 51, hallTop: 3, salt: 271828, oreChance: 0, treasure: 15, boulderRadius: [14, 38], scale: MISSION_SCALE, clear: SHIP_CLEARANCE},
    bots: {red: 24, blue: 24}, portalsTo: ['sparrow', 'freeport3', 'sparrow']},   // three exits (ℵ32), all on the Sparrow side
  // Canary: a tunneling mission. One giant square of rock (iron, turret ore, flux) with open space around it; flux
  // is rare at the edges and densest in the middle. Full of square bots ("dangerous, especially at close range", ℵ33)
  // that wake when shot ("activate after taking any amount of damage", ℵ33++). Like every mission it lasts 15 minutes.
  canary: {id: 'canary', name: 'Canary', kind: 'combat', mission: true, pvp: {},
    blurb: 'Mission. PvP Enabled.', bg: '#3d5560', shotGravity: 10, tiles: 'canary',
    gen: {layout: 'block', width: 233, height: 233, ring: 64, clear: SHIP_CLEARANCE, salt: 314159, oreChance: 0, iron: .16, turretOre: .025, fluxEdge: .015, fluxCore: .6, coreRadius: .5, seekerChance: .03},
    bots: {red: 16}, portalsTo: ['sparrow', 'freeport3']}
};
// Each Freeport belongs to one zone: Freeport I ↔ Finch I, Freeport II ↔ Finch II, Freeport III ↔ Sparrow I. Mission
// zones open off Sparrow I (their gold portal is there), so their exits and their home are on the Sparrow side:
// Sparrow I and Freeport III. Where a ship goes when it is sent home: the Freeport tied to its zone.
const HOME_FREEPORT = {freeport: 'freeport', freeport2: 'freeport2', freeport3: 'freeport3', finch: 'freeport', finch2: 'freeport2', sparrow: 'freeport3', pits: 'freeport3', canary: 'freeport3'};
// Derelict timer (ℵ16): an empty ship (nobody aboard) "now runs for 30 seconds in safe zones and 5 minutes in all
// other zones"; then it is saved and leaves the world (click it in the ship list to load it again). RETURN_SECONDS is
// the longer of the two. Critical ships have no timer (ℵ26).
const DERELICT_SECONDS = {safe: 30, other: 300};
const RETURN_SECONDS = DERELICT_SECONDS.other;
function derelictSeconds(id) { return ZONES[id]?.kind === 'safe' ? DERELICT_SECONDS.safe : DERELICT_SECONDS.other; }
// Overworld drop boxes (ℵ25): "Boxes now have 300 HP", "a 5 second delay before they can be damaged", "can not be
// damaged by bots", and despawn after 10 minutes — "1 HP damage inflicted every 2 seconds".
const LOOT_BOX = {hp: 300, damageDelay: 5, decayPerSecond: .5};
// Mission schedule. Every intervalSeconds the next zone in `rotation` opens for durationSeconds, with a fresh
// seed. Ships still inside when it closes are sent home to Freeport III (the Sparrow side). ℵ33: "starts a new mission zone every 45
// minutes. Missions last for 15 minutes."
const MISSIONS = {intervalSeconds: 45 * 60, durationSeconds: 15 * 60, rotation: ['pits', 'canary'], treasureEverySeconds: 300};
// Treasure blocks (The Pits): one roll from this table per block, plus extra score.
const TREASURE_LOOT = [['flux', 8], ['turret', 1], ['booster', 6], ['explosives', 16], ['sniper', 16], ['breaker', 8], ['iron', 16]];

// PvP (ships sharing a zone can shoot each other with RC turrets):
//   pvp: null                    no ship-to-ship damage (safe zones; Finch I by the owner's choice).
//   pvp: {}                      full damage for every ship (Finch II since ℵ28, Sparrow I, The Pits, Canary).
//   Hitting your own ship (a ricochet, running into your own slug) always does full damage, in any combat zone.
//   pvp: {sizeFull, sizeZero}    (unused at ℵ30) damage scales with the shooter's hull size in tiles.
// Combat rating (ℵ27++): "playerCount*400 + RCTurretCount*100 + (width+height)*20". In Finch zones a ship rated over
// 2500 has its turret fire rate cut (ℵ28 "Turret shooting speed will be reduced"); the penalty was 60% at ℵ30
// ("Increased the fire-rate penalty for ships with excessive ratings to 60%"): 60% longer between shots.
const COMBAT_RATING = {perPlayer: 400, perRCTurret: 100, perSize: 20, limit: 2500, fireRatePenalty: .6, zones: ['finch2']};   // Finch I: no PvP, so no penalty
function combatRating(players, rcTurrets, b) { return players * COMBAT_RATING.perPlayer + rcTurrets * COMBAT_RATING.perRCTurret + (b ? (b.r - b.l + 1) + (b.b - b.t + 1) : 0) * COMBAT_RATING.perSize; }
// This ship's rating: crew aboard (1 in single player), every turret on the hull, hull width + height in ship tiles.
function shipCombatRating() {
  if (typeof bounds === 'undefined' || !bounds) return 0;
  const players = typeof crew !== 'undefined' && crew?.size ? crew.size : (typeof netState !== 'undefined' && netState?.crew?.length) || 1;
  const turrets = typeof mounts !== 'undefined' ? mounts.filter(m => m.type === 'turret').length : 0;
  return combatRating(players, turrets, bounds);
}
function fireRateFactor(id = (typeof zone !== 'undefined' ? zone : null)) {
  return COMBAT_RATING.zones.includes(id) && shipCombatRating() > COMBAT_RATING.limit ? 1 + COMBAT_RATING.fireRatePenalty : 1;
}
// Every ammo type in the game at ℵ30, plus slug (it came later, ℵ35, in place of breaker; both are kept here).
// Slug: a heavy, very slow shell that hits hard and mines a rock tile in two (mine 250 → 562 per hit).
// Sources (changelog): sniper "same as standard" (ℵ14) then 150/shot (ℵ28++) → standard ≈ 100; breaker
// "twice standard" damage, faster, cheaper, and still destroys blocks in one hit (ℵ14, ℵ25); scatter −20% with
// less spread and flak −30% (ℵ26); trash "same damage as standard" (ℵ10) but decays over time (wiki), is free
// and capped at 50 stacks (ℵ13); punch/yank apply a fixed velocity (ℵ7) — 50 here for this easier build
// (ℵ33 later halved them anyway). Sniper bounces off rock (wiki: "very bouncy"). Unlisted numbers: PLACEHOLDER.
//   pellets/spread: one round fires this many projectiles in a fan (scatter).
//   burst: {after, count, damage, spread} — flak splits mid-flight into fragments.
//   decay: damage falls linearly to `decay` × damage at the end of the round's life (trash).
//   bounces: ricochets off rock (sniper).  rockBreaker: mines a rock tile in one hit (breaker).
//   impulse: + pushes the target away (punch), − pulls it toward the shooter (yank).
// Rebalanced to ℵ30 (5 Sep 2019) from the changelog, line by line:
//   ℵ7  punch/yank "damage was increased to the same as Standard Ammo" — the 50% cut came later (ℵ33, 8 Oct).
//   ℵ10 "All ammo types except Standard now have a 100% increased delay between shots" (AMMO_RELOAD below);
//       trash "now has the same damage as standard ammo"; flak's 50% penalty on its first projectile removed;
//       flak and scatter got 50% more lifetime and 300% more spread.
//   ℵ23 trash "randomly decays … in item form and in expando-boxes" — the items decay, not the bullet's damage.
//   ℵ26 scatter −20% damage and less spread; flak −30% damage.
//   wiki: scatter and flak are 5 projectiles each; scatter's damage depends on distance (strong up close).
// Mining: every round hits world tiles for WORLD_DAMAGE_SCALE × its damage (ℵ25: "Destructible blocks can now be
// damaged by any type of player bullet"; breaker "still destroys blocks in one hit"). Rock (1000 HP) takes
// standard 5, punch/yank 5, trash 5, sniper 3, scatter 3–8 pellets' worth depending on range, breaker 1.
// PLACEHOLDER (not published): scatter/flak per-pellet numbers, all speeds.
const AMMO = {
  // 100 a round: breaker is "twice standard" (ℵ14) at 200, and punch/yank/trash have "the same damage as standard".
  ammo:    {name: 'Standard ammo', damage: 100, speed: 90,  life: 2,   trail: '#f08a48', head: '#fff7c4'},
  scatter: {name: 'Scatter ammo',  damage: 32,  speed: 80,  life: .75, pellets: 5, spread: .2, decay: .35, trail: '#f0d050', head: '#ffe2c4'},
  flak:    {name: 'Flak ammo',     damage: 70,  speed: 70,  life: 1.6, burst: {after: .45, count: 5, damage: 21, spread: 1.1, speed: 55, life: .5}, trail: '#c8643a', head: '#ffffff'},
  sniper:  {name: 'Sniper ammo',   damage: 150, speed: 140, life: 2.4, bounces: 2, trail: '#d83848', head: '#e8fbff'},
  punch:   {name: 'Punch ammo',    damage: 100,  speed: 90,  life: 2,   impulse: 2, trail: '#60d070', head: '#ffd2f0'},
  yank:    {name: 'Yank ammo',     damage: 100,  speed: 90,  life: 2,   impulse: -2, trail: '#d080e0', head: '#dcd6ff'},
  breaker: {name: 'Breaker ammo',  damage: 200, speed: 110, life: 2,   rockBreaker: true, trail: '#b81c1c', head: '#ffd8cc'},
  slug:    {name: 'Slug ammo',     damage: 400, mine: 250, speed: 38, life: 4.5, trail: '#d0a010', head: '#f0d2a8'},
  trash:   {name: 'Trash ammo',    damage: 100, speed: 75,  life: 1.2, itemDecay: 45, trail: '#a0a0a0', head: '#d9e0bf'}
};
const AMMO_TYPES = Object.keys(AMMO);
// Turret reload: seconds between shots for each turret, times the ammo's reloadScale. Each turret keeps its own
// timer, so a mixed battery fires at different rates (ℵ28 capped DPS per ship the same way). PLACEHOLDER numbers.
// RC turrets are fired by whoever is at the helm. Burst and auto turrets (ℵ21 era) are fired through a turret
// controller in the same hull wall, which works up to two of that wall's turrets: a burst turret fires `burst` rounds `gap` s apart per
// trigger pull ("always fire 4 shots", ℵ21) and holds 16 rounds like every turret (ℵ6; raised to 32 only in ℵ33);
// an auto turret keeps firing while the trigger is held.
const TURRETS = {turret: {name: 'RC turret', reload: .4, capacity: 16}, starter_rc: {name: 'Starter RC turret', reload: .7, capacity: 16},
  burst: {name: 'Burst turret', reload: 1.1, burst: 4, gap: .09, capacity: 16}, auto: {name: 'Auto turret', reload: .16, capacity: 16}};
// ℵ21: "turret controllers, which can be used to control two turrets simultaneously".
const TURRET_CONTROLLER = {reach: 2.8, turrets: 2};
// Diamond-tile turret ore (2019): one of these, with equal odds.
const TURRET_ORE_DROPS = ['turret', 'turret_burst', 'turret_auto'];
// World tiles (rock, iron, turret ore, flux) use drednot's HP scale. The changelog says ℵ35 (27 Nov 2019) cut
// world tile health by 30% and then by another 100 HP, leaving the 600 HP it kept until 2024, so ℵ30 tiles had
// about 1000. Ammo hits world tiles for 2.25× its listed damage: standard (100 here) does 225, the figure drednot
// used for standard ammo, so a rock tile takes 5 standard rounds. Breaker ammo still breaks a tile in one hit (ℵ25).
// Treasure keeps the 4× ratio it had here before. PLACEHOLDER: the exact ℵ30 numbers aren't published.
const WORLD_TILE_HP = {rock: 1000, iron: 1000, ore: 1000, flux: 1000, treasure: 4000};
const WORLD_DAMAGE_SCALE = 2.25;
// ℵ10: every ammo type except standard waits twice as long between shots.
const AMMO_RELOAD = {ammo: 1, scatter: 2, flak: 2, sniper: 2, punch: 2, yank: 2, breaker: 2, slug: 2, trash: 2};
function turretDef(m) { return TURRETS[m?.starterRC ? 'starter_rc' : m?.kind || 'turret'] || TURRETS.turret; }
function turretReload(m) { return turretDef(m).reload * (AMMO_RELOAD[m?.ammoType] || 1) * fireRateFactor(); }
function turretCapacity(m) { return turretDef(m).capacity || 16; }
function isAmmo(type) { return Object.hasOwn(AMMO, type); }
// Ship shields (ℵ30): base + 100 per ship expansion; constant passive regeneration (ℵ10+), much faster in
// safe zones. Shield booster: 2-second use (ℵ25), restores 500 (wiki). base/regen/delay are PLACEHOLDERS.
// Shield boosters charge after use: the booster is spent at once and heals boosterAmount when its charge completes
// (boosterChargeSeconds, a bar under the shield bar shows it); one can charge at a time. Charge time is a PLACEHOLDER.
const SHIELDS = {base: 1000, perExpansion: 100, regenPerSecond: 15, regenDelay: 4, safeZoneMultiplier: 12, boosterAmount: 500, boosterUseSeconds: 2, boosterChargeSeconds: 6};
// With shields down, a hit takes this fraction of the projectile's damage off the tile, turret or thruster it strikes.
const TILE_DAMAGE_FACTOR = .24;
// Each placed block and machine has its own health (by item type; anything not listed has 100). A block takes ~17
// standard rounds once the shields are down; a light ladder about half that, a fabricator over twice as many.
const ITEM_HP = {block: 100, wedge: 100, storage: 100, glass: 40, ladder: 50, walkway: 60, walkway_wedge: 60, net: 40, sign: 30, paint: 30,
  hatch: 80, starter_hatch: 80, loader: 80, pusher_block: 80, door: 120, spawn: 80, comms: 150, ejector: 120, shredder: 150, shredder_gold: 200,
  recycler: 250, anchor: 300, fab_starter: 250, fab_machine: 250, fab_engineering: 250, fab_munitions: 250,
  thruster: 80, starter: 80, turret: 120, starter_rc: 120, turret_burst: 150, turret_auto: 150, turret_controller: 80};
function itemMaxHp(type) { return ITEM_HP[type] || 100; }
// Critical ships (shields at 0):
//   ℵ26 "Bullets have a 33% chance of hitting most objects, but wall blocks and doors will always block bullets and be
//        hit." "Objects destroyed by bullets have a 10% chance of being deleted." Otherwise they are ejected (PvP
//        zones — every combat zone at ℵ30). "Starter items will never be destroyed or ejected by bullet damage."
//   ℵ28 "Ship thrust is now significantly reduced while a ship is critical" — a 50% acceleration penalty (ℵ31+
//        replaced "a 50% acceleration penalty" with a speed penalty).
//   ℵ28 "Bullets hitting critical ships now have a chance to shrink them." — hull tiles never break; a hit on
//        the hull may instead shrink that side by one row (shrinkChance is a PLACEHOLDER).
//   ℵ32 "Ships will no-longer shrink under 8x8 ship tiles when shot." (hull included: (r−l+1) × (b−t+1)).
//   ℵ26 "bullets will penetrate critical ships" — loose cargo near the hit is thrown about, and stacks right
//        at the hit are blown out of the ship (as loot, never deleted).
const CRITICAL = {shrinkChance: .08, minSize: 8, cargoKickRadius: 3, cargoEjectRadius: 1.2, cargoKick: 9, objectHitChance: .33, deleteChance: .1, thrustFactor: .5};
const STARTER_ITEMS = ['starter', 'starter_rc', 'starter_hatch', 'fab_starter'];
function isStarterTile(t) { return !!t && (STARTER_ITEMS.includes(t.type) || !!t.starterRC || (t.type === 'fabricator' && t.kind === 'starter')); }

// ℵ25: "Zones will now only regenerate when 90% of the map is destroyed", after "a 10 minute delay" with a visible
// timer, with a new seed each time. ℵ25+: "also reset if the number of empty tiles increases by 5% of the total number
// of tiles" (every tile of the map, rock or open).
const REGEN = {clearFraction: .9, emptyGrowth: .05, delaySeconds: 600};
function regenDue(mined, rockTotal, tileTotal) { return rockTotal > 0 && (mined >= rockTotal * REGEN.clearFraction || (tileTotal > 0 && mined >= tileTotal * REGEN.emptyGrowth)); }
// Scheduled reset: off. ℵ25 ended timed regeneration ("only regenerate when…"). Seconds; 0 turns it off.
const ZONE_RESET_SECONDS = 0;
const BOT_RESPAWN_SECONDS = 30;
// Bots fire their volley one shot at a time (volleyGap s apart), wait `interval` between volleys, and hold fire
// for arrivalGrace s after a ship enters the zone. Portals are bot-free: bots never spawn, path or loiter within
// portalKeepout of one and ignore ships inside that radius, so nobody gets camped on arrival. PLACEHOLDERS.
const BOT_RULES = {volleyGap: .22, arrivalGrace: 4, portalKeepout: 28};                                                     // PLACEHOLDER

// Per-species stats. hp counts player bullets (1 hit = 1 hp); radius is world units. PLACEHOLDER numbers.
const BOT_TYPES = {
  // v33: red raiders are much bigger; green bots are huge and very tough.
  red:   {label: 'Red raider',  hp: 500,  radius: 4.2, ranged: true,  shots: 3, spread: .03, interval: 9, damage: 35, shotType: 'ammo',  thrust: 7, minimap: '#ff4c4c', tag: 'RED', body: '#e04e4e'},
  green: {label: 'Green scout', hp: 5000, radius: 7.5, ranged: true,  shots: 3, spread: .03, interval: 7, damage: 20, shotType: 'punch', thrust: 16, minimap: '#63ff30', tag: 'GRN', body: '#55d54f'},
  // ℵ15: Sparrow's new variants do contact damage instead of shooting.
  // saw: the radius is the saw's outer rim (bot_saw.png, 156px) and the body is drawn at 126/156 inside it,
  // so the physics circle is the teeth. ℵ15 blue bots damage ships by ramming.
  // Silver bots: shooters like the red raiders, found only in Finch II and Sparrow I; they carry iron.
  silver: {label: 'Silver bot', hp: 600, radius: 2.4, ranged: true, shots: 2, spread: .03, interval: 9, damage: 30, shotType: 'scatter', thrust: 7, minimap: '#d6dde3', tag: 'SLV', body: '#b9c2ca'},
  // Canary seekers: dormant as rock tiles until shot, then they wake and hunt the nearest ship (contact damage).
  // Seekers are square (bot_square from the asset pack, square body) and fast: top speed is thrust/2 (40 → 20, the
  // quickest bot; blue rammers 13).
  seeker: {label: 'Seeker', hp: 300, radius: 1.7, square: true, density: 45, smart: true, ranged: false, contact: 30, contactInterval: 1, knockback: 3, thrust: 40, minimap: '#cfefff', tag: 'SEK', body: '#a9d8f0', dormant: true},
  blue:  {label: 'Blue rammer', hp: 800,  radius: 3.0, saw: true, sawSpin: 7, ranged: false, contact: 60, contactInterval: 1.2, knockback: 14, shipKnock: 9, thrust: 26, minimap: '#4aa8ff', tag: 'BLU', body: '#4a8cff'}
};

// Drops (ℵ19): "Red bots now only drop resources. Blue bots drop ammo and rare items. All rare items (RC/Burst/Auto)"
// share one chance. ℵ28: blue bots' rare rate halved; "Red bots now drop rare items at 1/3 of this new rate". Green bots
// (ℵ25) "always drop two very rare items"; ℵ30 flux crystals "have replaced the hand-pusher drop from green bots".
// Counts and rare chances are PLACEHOLDERS (not published).
// Canary's iron tiles are its reward: each one drops 64 iron (four stacks).
const CANARY_IRON_DROP = 64;
// Golden shredders are never dropped or crafted: ℵ19 made the old (then rare) shredders "golden" when shredders became
// craftable again. Existing ones keep working (no cooldown).
const GOLDEN_SHREDDER_CHANCE = 0, SHRED_COOLDOWN = 1.5;
const BOT_RARE = {blue: .2, red: .2 / 3};   // chance of one rare item (RC, burst or auto turret, equal odds) per kill
const BOT_DROPS = {
  red: [['iron', 16], ['explosives', 16]],
  silver: [['iron', 16]],
  green: [['flux', 4], ['punch', 16]],
  // ℵ19: blue bots drop ammo and rare items; ℵ21: never trash.
  blue: [['ammo', 8], ['sniper', 8]],
  // ℵ30: silica crystals came with flux; seekers carry them.
  seeker: [['silica', 4]]
};

// Ingredients beyond Iron (COST). ℵ30: pushers of both kinds are crafted with flux. The handheld pusher costs 8 flux and
// nothing else (as in the 2019 builds); the stationary pusher's amounts are PLACEHOLDER.
// Ammo: 1 iron + 1 explosive (wiki); trash is free (ℵ7+); breaker is cheaper but crafts 1 (ℵ14).
const RECIPE_EXTRA = {fuel: {explosives: 1}, ammo: {explosives: 1}, scatter: {explosives: 1}, flak: {explosives: 1}, sniper: {explosives: 1}, punch: {explosives: 1}, yank: {explosives: 1}, breaker: {explosives: 1}, slug: {explosives: 2}, pusher: {flux: 8}, pusher_block: {flux: 2, silica: 2}, loader: {flux: 2}, glass: {silica: 1}};
// Ammo recipes craft 4 rounds (ℵ29+, 31 Aug 2019: "Ammo recipes that crafted 3 items now craft 4");
// breaker and trash were never in that group (ℵ14: "All ammo types except trash and breaker…").
const RECIPE_YIELD = {glass: 2, ammo: 4, scatter: 4, flak: 4, sniper: 4, punch: 4, yank: 4, breaker: 1, slug: 2, trash: 1};
// Recipes with no ingredients at all (trash ammo, ℵ7+ / ℵ23 "it can now always be crafted").
const FREE_RECIPES = ['trash'];

// Fabricator types (ℵ18, 7 June 2019: "three different fabricator types for crafting specific kinds of
// items"). Recipe lists follow the unofficial wiki (Engineering / Machine / Munitions / Starter pages).
// Legacy, per the design for this build: crafts every kind of fabricator. A placed fabricator is terrain
// type 'fabricator' with a `kind`; the item that places each kind is `item`.
// Footprints in ship tiles [width, height], top-left cell first. Recycler 3×4, anchor 3×3, comms station 1×2 and
// spawn point 1×1 use the game's own sprites (recycler.png, anchor.png, comms_station.png, spawn.png, 40 px a tile).
const MACHINE_SIZE = {fabricator: [2, 3], storage: [2, 2], turret_controller: [1, 3], door: [1, 2], recycler: [3, 4], anchor: [3, 3], comms: [1, 2], spawn: [1, 1]};
// Standing machines placed on the grid (clear area, supported along the bottom), walked through, not solid.
const STANDING_MACHINES = ['anchor', 'spawn'];
// Machines placed freely (not snapped to the grid) on a surface, then fixed in place; crew and items pass through them.
// Loaders feed whichever one covers the tile they face.
const PHYSICS_MACHINES = ['fabricator', 'recycler', 'comms'];
// Recycler (wiki: "converts items back to the materials it was made out of with a small loss"; 16 metal, 20 s).
// ℵ14 "Returns approximately 50%… Does not work on uncraftable items"; ℵ25 "Increased recycler yield from 50% to 80%".
// Rounded down. A handheld pusher (8 flux) gives back flux (ℵ30: flux "can also be obtained by recycling hand-pushers").
const RECYCLE_RETURN = 0.8;
const RECYCLE_SWAP = {};
// Seconds a recycler works on one stack before dropping the resources. PLACEHOLDER (not published).
const RECYCLE_SECONDS = 3;
// Most fuel or explosives a loader will put into one thruster tank.
const THRUSTER_TANK = 16;
// Thruster force (N). Raised 1.5× from 900 / 1600 / 1100 so ships handle better; a ship's top speed is just force ÷
// (mass × drag) — there is no speed cap.
const THRUSTER_FORCE = {starter: 1350, fuel: 2400, explosives: 1650};
// Comms station (ℵ14): talk to every ship in the zone. Ordinary chat stays aboard your own ship.
const COMMS_RANGE = 2.5;
// Spawn points (ℵ14): a joining player appears at a random spawn point set exactly to their rank, else at the helm.
// In this build only the captain edits door and spawn ranks; a door or spawn point starts set to its placer's rank.
const SPAWN_RANKS = ['captain', 'crew', 'guest'];
// Ship size, in ship tiles. ℵ10+ (16 Mar 2019): "Ships now have a maximum size of 80x80 blocks"; ℵ16: "Added a
// minimum ship size (4x4 ship blocks)".
const SHIP_LIMITS = {minW: 4, minH: 4, maxW: 80, maxH: 80};
// Signs (ℵ30): "short messages inside your ship"; "Added a limit of 32 signs per ship". Colored panels (ℵ31): "The
// color can be selected with R, or copied from another colored panel" — here they colour the ship's background.
// Recipes PLACEHOLDER (1 iron each, Engineering fabricator). Message length PLACEHOLDER.
const SIGN_MAX = 80, SIGN_LIMIT = 32;
const PAINT_COLORS = ['#ffffff', '#9e9e9e', '#3a3a3a', '#000000', '#e53935', '#ff9800', '#fdd835', '#43a047', '#00bcd4', '#1e88e5', '#8e24aa', '#ec407a', '#795548'];
const PAINT_DEFAULT = '#9e9e9e';
// Build and dismantle times (ℵ29+, 31 Aug 2019): "Blocks can be placed or destroyed in 0.2 seconds, and other objects
// in 1 second. Expanding or shrinking a ship takes 1 second." Blocks are the one-tile pieces of the grid.
const BUILD_SECONDS = {block: .2, object: 1, resize: 1};
const BLOCK_PIECES = ['block', 'wedge', 'walkway', 'walkway_wedge', 'ladder', 'net', 'glass', 'paint', 'sign'];
function buildSeconds(type) { return type === 'embiggener' || type === 'shrinker' ? BUILD_SECONDS.resize : BLOCK_PIECES.includes(type) ? BUILD_SECONDS.block : BUILD_SECONDS.object; }
const FABRICATORS = {
  starter:     {name: 'Starter fabricator',     item: 'fab_starter',     badge: 'official-fab_t_starter',
                recipes: ['block', 'ladder', 'walkway', 'net', 'wrench', 'door', 'booster', 'ammo', 'fab_machine', 'fab_engineering']},
  engineering: {name: 'Engineering fabricator', item: 'fab_engineering', badge: 'official-fab_t_engineering',
                recipes: ['wrench', 'shredder', 'repair', 'booster', 'embiggener', 'shrinker', 'block', 'glass', 'wedge', 'ladder', 'walkway', 'walkway_wedge', 'net', 'door', 'storage', 'pusher', 'spawn', 'anchor', 'sign', 'paint']},
  machine:     {name: 'Machine fabricator',     item: 'fab_machine',     badge: 'official-fab_t_machine',
                recipes: ['hatch', 'ejector', 'loader', 'pusher_block', 'turret_controller', 'thruster', 'recycler', 'comms', 'fab_machine', 'fab_engineering', 'fab_munitions']},
  munitions:   {name: 'Munitions fabricator',   item: 'fab_munitions',   badge: 'official-fab_t_munitions',
                recipes: ['ammo', 'scatter', 'flak', 'sniper', 'punch', 'yank', 'breaker', 'slug', 'trash', 'fuel', 'booster']},
  legacy:      {name: 'Legacy fabricator',      item: 'fabricator',      badge: 'official-fab_t_legacy',
                recipes: ['fab_starter', 'fab_machine', 'fab_engineering', 'fab_munitions', 'fabricator']}
};
const FAB_ITEMS = Object.fromEntries(Object.entries(FABRICATORS).map(([kind, f]) => [f.item, kind]));
function isFabItem(type) { return Object.hasOwn(FAB_ITEMS, type); }
function fabKind(t) { return FABRICATORS[t?.kind] ? t.kind : 'legacy'; }

// Already in this codebase but added to drednot.io AFTER ℵ30. Kept for now; listed for the next pass.
const POST_BUILD_FEATURES = [
  ['colored panels', 'ℵ31, 12 Sep 2019'],
  ['overworld drop boxes merging; 8×8 shrink limit', 'ℵ32, 19 Sep 2019'],
  ['missions, The Pits as a mission, Canary and its square bots, item loaders', 'ℵ33, 8 Oct 2019'],
  ['Freeport anchors', 'ℵ34, 24 Oct 2019'],
  ['fuel-burning placeable thrusters + fuel; slug ammo', 'ℵ35, 27 Nov 2019'],
  ['explosives as fuel / thruster fuel tanks', 'ℵ35, 27 Nov 2019'],
  ['silica crystals and glass', 'ℵ40, 23 Apr 2020']
];

function zoneDef(id = zone) { return ZONES[id] || ZONES[START_ZONE]; }
function isCombatZone(id = zone) { return zoneDef(id).kind === 'combat'; }
function zoneHalf(id = zone) {
  const d = zoneDef(id);
  if (d.half) return d.half;
  // The grid is ZONE_SCALE times the listed size (zone-generator.js: odd sizes, so the entry sits at the centre).
  const k = d.gen.layout === 'block' ? 1 : (d.gen.scale || 1), odd = n => n * k - (k > 1 && (n * k) % 2 === 0 ? 1 : 0);
  return {w: (odd(d.gen.width) - 1) * 2 + 8, h: (odd(d.gen.height || d.gen.width) - 1) * 2 + 8};
}
// Expansions beyond the 10×7 starter interior, each worth SHIELDS.perExpansion.
function shipExpansions(b = (typeof bounds !== 'undefined' ? bounds : null)) { return b ? Math.max(0, (b.r - b.l - 10) + (b.b - b.t - 7)) : 0; }
function shipMaxHP(b = (typeof bounds !== 'undefined' ? bounds : null)) { return SHIELDS.base + SHIELDS.perExpansion * shipExpansions(b); }
function shipSize(b = (typeof bounds !== 'undefined' ? bounds : null)) { return b ? (b.r - b.l + 1) * (b.b - b.t + 1) : 0; }
function pvpMultiplierFor(size, id) {
  const r = (ZONES[id] || {}).pvp;
  if (!r) return 0;
  if (r.sizeZero == null) return 1;
  return Math.max(0, Math.min(1, (r.sizeZero - size) / (r.sizeZero - r.sizeFull)));
}
function pvpMultiplier(size = shipSize(), id = zone) { return pvpMultiplierFor(size, id); }
// Ship names: a new ship given no name gets a random one (two word lists, code only).
const SHIP_NAME_PARTS = [
  ['Rusty', 'Brave', 'Silent', 'Golden', 'Iron', 'Crimson', 'Lucky', 'Wandering', 'Stubborn', 'Midnight', 'Copper', 'Humble', 'Restless', 'Electric', 'Jolly', 'Hollow', 'Swift', 'Ancient', 'Clever', 'Lonely', 'Mighty', 'Little', 'Flying', 'Cosmic'],
  ['Finch', 'Sparrow', 'Pelican', 'Barge', 'Lantern', 'Anvil', 'Comet', 'Kettle', 'Gull', 'Raven', 'Pioneer', 'Drifter', 'Hauler', 'Tugboat', 'Zeppelin', 'Ferret', 'Beacon', 'Gizmo', 'Nomad', 'Marauder', 'Teapot', 'Junker', 'Albatross', 'Dredger']];
function randomShipName(random = Math.random) { const [a, b] = SHIP_NAME_PARTS; return a[Math.floor(random() * a.length)] + ' ' + b[Math.floor(random() * b.length)]; }
function cleanShipName(name) { return String(name ?? '').replace(/[<>\x00-\x1f]/g, '').replace(/\s+/g, ' ').trim().slice(0, 32); }
// Leaderboard points (press "/"). PLACEHOLDER values; ℵ26-era renames are limited to once per hour.
const SCORE = {rock: 1, ore: 10, treasure: 250, bot: {red: 50, silver: 60, green: 120, blue: 80, seeker: 40}, pvpPer100: 5, missionEnter: 25};
const RENAME_COOLDOWN_SECONDS = 3600;
function recipeNeeds(type) {
  if (typeof FREE_RECIPES !== 'undefined' && FREE_RECIPES.includes(type)) return {};
  if (typeof COST === 'undefined' || !COST[type]) return RECIPE_EXTRA[type] && typeof COST !== 'undefined' && TYPES.includes(type) ? {...RECIPE_EXTRA[type]} : null;
  return {iron: COST[type], ...(RECIPE_EXTRA[type] || {})};
}
if (typeof module !== 'undefined' && module.exports) module.exports = {DERELICT_SECONDS, derelictSeconds, COMBAT_RATING, combatRating, BOT_RARE, regenDue, BUILD_SECONDS, BLOCK_PIECES, buildSeconds, SIGN_LIMIT, SPAWN_ZONES, LOOT_BOX, ITEM_HP, itemMaxHp, GOLDEN_SHREDDER_CHANCE, SHRED_COOLDOWN, ZONE_SCALE, SHIP_CLEARANCE, THRUSTER_FORCE, PHYSICS_MACHINES, SIGN_MAX, PAINT_COLORS, PAINT_DEFAULT, SHIP_LIMITS, RECYCLE_SECONDS, THRUSTER_TANK, MACHINE_SIZE, STANDING_MACHINES, RECYCLE_RETURN, RECYCLE_SWAP, COMMS_RANGE, SPAWN_RANKS, WORLD_TILE_HP, WORLD_DAMAGE_SCALE, HOME_FREEPORT, RETURN_SECONDS, TURRET_ORE_DROPS, TURRET_CONTROLLER, TURRETS, AMMO_RELOAD, BOT_RULES, BUILD, START_ZONE, PORTAL_ARRIVAL, ZONES, MISSIONS, TREASURE_LOOT, CRITICAL, STARTER_ITEMS, AMMO_TYPES, SCORE, RENAME_COOLDOWN_SECONDS, randomShipName, cleanShipName, REGEN, ZONE_RESET_SECONDS, BOT_TYPES, BOT_DROPS, RECIPE_EXTRA, RECIPE_YIELD, FABRICATORS, FAB_ITEMS, AMMO, SHIELDS, TILE_DAMAGE_FACTOR, zoneDef: id => ZONES[id] || ZONES[START_ZONE], shipSize, shipMaxHP, pvpMultiplier: pvpMultiplierFor};
