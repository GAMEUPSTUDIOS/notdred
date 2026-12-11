# notdred
a faithful modular, and easily moddable recreation of drednot.io or dredark.

**Current version:** notdred.io — v78 (ℵ30 build)

*Formerly "Freeport Shipyard".* An unofficial, fan-made recreation of drednot.io (Deep Space Airships) as it was in 2019; not affiliated with drednot.io.

Drednot-inspired construction sandbox with native C++ Box2D physics and an authoritative Node.js crew server.

## Build target: drednot.io ℵ30, 5 September 2019

The game recreates Deep Space Airships as it was when flux crystals were added. All build-specific rules live as data in `dist/modules/era.js`. Each value there is either cited (changelog, 2019 Help page, community wiki) or marked PLACEHOLDER.

**Zones and portals (2019 layout).** In 2019 Sparrow sat between the two Finch zones; that changed in ℵ47, September 2020.

```
Freeport I ── Finch I ──┐               ┌── Finch II ── Freeport II
                        └── Sparrow I ──┘
                              │
                         Freeport III
```

- Freeport I, II and III are safe zones with docks; weapons are disabled.
- **New ships start in Finch I or Finch II**, at random (ℵ17's spawn zones). A ship loaded from the ship list comes back in a Freeport.
- Finch I keeps the original cave map exactly and has 40 red bots. Finch II has wider caves and 60 red bots. Sparrow I has the richest diamond-tile ore (3× Finch I, per the wiki), 24 red bots, 28 blue rammers (ℵ15 contact-damage bots) and 2 green bots ("Only two will spawn at a time", ℵ25). The changelog gives no bot counts; these are for caves 3× the 2019 size.
- **PvP in every combat zone.** ℵ28 re-enabled PvP in both Finch zones. A ship's combat rating (ℵ27++) is players × 400 + RC turrets × 100 + (width + height) × 20; in Finch, a ship rated over 2500 fires its turrets 60% slower (the ℵ30 penalty). The minimap shows the rating when it applies.
- Combat-zone portals are placed from each zone's cave seed. The first one always sits on the entry cavern at (0,0).
- Fly onto a portal and press Q at the helm. As the 2019 Help page says, you arrive at a random position in the linked zone.

**Regeneration (ℵ25/ℵ25+).** A zone regenerates once 90% of its rock is destroyed, or once its open tiles have grown by 5% of all the map's tiles, whichever comes first. A 10-minute countdown shows on the minimap, then the zone rebuilds with a new seed. There is no timed reset (ℵ25: zones "only regenerate" this way).

**Flux (ℵ30).** Green bots drop flux crystals instead of the handheld pusher. Flux crafts the handheld pusher and the new stationary pusher, and recycling a handheld pusher gives flux back. The stationary pusher is a 1×1 background machine: press R to aim its beam, and it drives cargo, boxes and players until the beam meets a solid tile.

**Drops.** Red bots drop resources (iron and explosives); blue bots drop ammo and sometimes a rare RC, burst or auto turret; red bots get a rare one a third as often (ℵ19, ℵ28). Drop boxes have 300 HP, can't be damaged for their first 5 seconds or by bots, and lose 1 HP every 2 seconds, so they vanish after 10 minutes (ℵ25).

**Still in this codebase but added to drednot.io after ℵ30.** These are listed in `era.js`. Each follows the changelog entry that added it:
- Colored panels (ℵ31): R picks the colour for new panels; clicking a panel with one in hand copies its colour.
- Overworld drop boxes merging and the 8×8 shrink limit (ℵ32), missions, The Pits as a mission, Canary and its square bots, item loaders (ℵ33), Freeport anchors (ℵ34), fuel-burning thrusters, fuel and slug ammo (ℵ35), silica and glass (ℵ40).

**Missions (ℵ33): The Pits and Canary.**
- Every 45 minutes a mission zone opens for 15 minutes, alternating between The Pits and Canary, each time with a fresh layout.
- While a mission runs, a gold portal opens in Sparrow I (not in the Freeports or other zones). When it closes, ships still inside are sent home to Freeport III. Each Freeport belongs to one zone (I ↔ Finch I, II ↔ Finch II, III ↔ Sparrow I), and mission zones sit on the Sparrow side: their exits lead to Sparrow I and Freeport III.
- **The Pits** has full PvP, brown brick caves, red and blue bots, and 3 exits. It starts with 15 treasure blocks (ℵ25: "5-6 per pit", three pits), and another appears every 5 minutes (ℵ25). Each treasure block drops one roll of `TREASURE_LOOT`.
- **Canary** has PvP and few bots besides its square bots. It is all about mining: its rock has rich iron seams and flux seams.
- Dev menu (F2) → *Missions*:
  - **Spawn mission now** (pick the zone).
  - **End current mission**.
  - **Advance 5 min**: adds a treasure block.
- On a server, the zone bus runs one schedule for every ship.

**Empty ships (ℵ16 derelict timer).** 30 seconds after the last crew member leaves a ship in a safe zone, or 5 minutes elsewhere, the ship is saved and leaves the world (one in a combat zone is returned to the Freeport tied to that zone).

**Critical ships.**
- With shields up, shots stop at the hull and drain shields.
- Once shields are down, shots phase through the hull (ℵ26). Wall blocks and doors always stop a round and take the hit; any other object is hit 33% of the time, and otherwise the round flies on past it (ℵ26). Each hit takes `TILE_DAMAGE_FACTOR` × damage off that piece until it breaks. A path with nothing in it lets the shot fly out the other side.
- A broken piece is ejected as loot with whatever it held; 10% of the time the piece itself is lost (ℵ26).
- Hull tiles never break. A hit on the hull may instead shrink that side by one row (ℵ28), but never below 8×8 (ℵ32). Tiles in the cut strip break off as loot, and corner attachments slide inward.
- Starter thrusters, starter RCs, the starter hatch and the starter fabricator are never damaged, destroyed or ejected (ℵ26). They also block a shrink that would cut them off.
- Thrust is halved while a ship is critical (ℵ28). There is no critical timer: a critical ship stays where it is until its shields recover (ℵ26).
- Loose cargo near a hit is knocked about. Stacks right at the hit are blown out of the hull as loot, never deleted.
- A damaged block, tile or attachment darkens as it loses health and shows a health bar across its top: green, then yellow, then blinking red below 30%.

## Ammo (all ℵ30 types)

`AMMO` in `era.js` holds damage, speed, life and each type's special behaviour:

| Ammo | Damage | Behaviour |
|---|---|---|
| Standard | 100 | — |
| Scatter | 6 × 24 | Fan of pellets, short range |
| Flak | 35 | Shell bursts into 8 × 14 fragments |
| Sniper | 150 | Fast; ricochets off rock twice |
| Punch | 50 | Pushes the target |
| Yank | 50 | Pulls the target |
| Breaker | 200 | Mines any rock in one hit; crafts 1 |
| Trash | 100 | Decays in flight; free to craft; crafts 1 |

All except breaker and trash craft 4 rounds from 1 iron and 1 explosive.

Neither texture pack has the per-ammo icons. Until they are added, every ammo type uses the game's standard-ammo icon (`SPRITE_FILE` in `game.js`). To use a real icon, drop e.g. `sprites/sniper.png` in and remove its entry. Each type has its own projectile colour.

## Canary: tunneling mission (v34)
- Canary is one giant square of rock (65×65 tiles) with open space all round it, where ships arrive and the portals stand.
- The square holds iron, diamond turret ore and flux. There's only a little flux near the outside (about 1.5% of tiles); most of it is in the middle (about a third of the tiles there). Crews tunnel in for it.
- About 3% of the rock is dormant seekers, buried all through the square.
- **Seekers are smart.** Awake seekers near a ship hunt as a pack. The nearest one rams. The others work out the ship's escape route (the shortest way back out through the tunnels), go round to it and park there one behind another, leaning toward the ship. They are heavy, so a seeker in a tunnel is a plug you have to shoot out. In the open they surround the ship from different sides instead.
- **The mission ends after 3 hours, or as soon as 90% of the square is mined.** The mission bar shows progress (for example "42% / 90% mined") and the clock in h:mm:ss. No other mission starts while Canary is running.

## Turrets and bots (v27)
- v33: red raiders are much larger (radius 2.4 → 4.2). Green bots are huge (radius 3 → 7.5) with 5000 health, about 50 standard rounds. Bot bullets now leave from the bot's centre, so a big bot hugging a ship still hits it.

- **Turret reload.** Each RC turret has its own reload timer: RC turret 0.4 s, starter RC 0.7 s. Heavy ammo multiplies it (sniper ×2.2, breaker ×2, scatter ×1.6, flak ×1.4, punch/yank ×1.2, trash ×0.8). See `TURRETS` and `AMMO_RELOAD` in `era.js`.
- **Loading.** Clicking an RC with ammo in hand takes only what fits (up to 16) and leaves the rest in your hand. A full turret takes nothing.
- **Bots** have less HP:
  - red: 500 (5 standard rounds);
  - green: 700;
  - blue: 800.

  They fire their 3-shot volley one shot at a time, then wait 9 s (red) or 7 s (green). They hold fire for 4 s after you arrive in a zone.
- **Portals are bot-free.** Within 28 m of a portal:
  - bots never spawn, path or loiter there; any that drift in are pushed back out;
  - bots ignore a ship parked there, so arrivals can't be camped.

  These rules are in `BOT_RULES`.

## Multiplayer only (v31)
- There is no single-player mode, local save or local simulation. The main menu asks for a **server address** and an optional **token** (the host's `DEV_TOKEN`, for developer controls), plus your name.
  - When the page is opened from a notdred.io server, the address is filled in and it connects by itself.
- **Every ship on the server shows as a card**: yours in green, marked *Owned*, and other players' in blue, with crew count and zone. There is also a *New Ship* card. Use *Search* and *Owned* to filter. The list refreshes every few seconds.
- **Empty ships go home.** One minute after the last crew member leaves, the ship is returned to the Freeport tied to its zone. The menu card shows the countdown. The next time anyone joins, the ship is in that Freeport.
  - Zone to Freeport: Finch I → Freeport I, Finch II → Freeport II, Sparrow I → Freeport III, The Pits / Canary → Freeport I.
- **Critical ships are towed home.** When a ship goes critical in a combat zone, a one-minute countdown starts and shows in red for the crew. When it runs out, the ship is sent to its zone's Freeport. The countdown keeps running even if shields come back; leaving the zone through a portal clears it.
- Server setting: `SHIP_RETURN_MS` (default 60000).

## Shared worlds (v28)

Each zone has **one shared world** on the server (`server/zone-sim.cjs` running `server/zone-runtime.js`). It holds that zone's:
- rock and boulders;
- bots and their bullets;
- loose loot and all projectiles;
- **the hull of every ship in the zone**.

Ships collide with each other and shove each other, push the same boulders, fight the same bots, and pick up the same loot. Bots go for whichever ship is nearest.

Each ship's room (`server/room.cjs`) still simulates its interior and crew. Every tick it sends its zone its thrust, knockbacks and shots, and gets back its position, damage (shields, or tiles once critical), loot taken in by its hatches, and score for its kills and mining.

PvP rules, missions, regeneration and the 3-hour reset work as before, decided once per zone. A zone's world is created when the first ship arrives and dropped 2 minutes (`ZONE_IDLE_MS`) after the last one leaves; its loose loot goes with it.

## Free placement, booster charge, original art (v51)

- **Expando boxes, fabricators, recyclers and comms stations are placed freely:** exactly where you aim horizontally (no grid), resting on the first surface below the aim (the floor, a block, walkway, glass, paint, loader, pusher, hatch or door). With nothing to stand on they can't be placed. A preview outline shows where it will land (green: OK, red: not).
- **Shield boosters charge before they heal:** using one (2 s) spends it and starts a 6-second charge. A blue bar under the shield bar fills up, and the ship heals when it completes. One booster charges at a time; other ships see the bar too.
- **Original art first:** the original asset pack's item icons are used wherever the pack has one, and drednot's fetched icons only fill the gaps. Turret icons are built from the pack's turret pieces. The image fetch script never replaces existing images (it had overwritten 41 sprites with today's versions).

## Pusher settings, captains, turrets (v50)

- **Pusher settings window** (right-click a pusher), laid out like drednot's configuration panel:
  - **Max. Beam Length** and **Target Speed**, set with ◀ ▶ buttons or typed.
  - **Default Mode** and **Filtered Mode** (push, pull or off).
  - **Filter by Inventory**: also match expando boxes, machines and crew carrying a filtered item.
  - **Three item filter slots**: click one to pick an item, Clear to empty it.
  - The first object in the beam uses the filtered mode when it matches a filter, and the default mode otherwise. Old pushers convert automatically.
- **Several captains:** captains can promote players to captain, and every captain has captain powers (MOTD, ranks, kick, ban, doors, spawn points). The ship's owner can't be demoted, kicked or banned, and only the owner can demote or remove another captain.
- **Name tags** take the player's rank colour: captain blue, crew yellow, guest grey.
- **Silver bots fire scattershot** (each shot is the 5-pellet spread).
- **Turrets:** mounted turrets are drawn at each official sprite's own proportions (the auto turret's action and the starter RC were squashed). Turret item icons are put together from the game's own barrel and action pieces until drednot's own item icons are fetched.

## Physics machines and loader swing (v49)

- **Fabricators, recyclers and comms stations are placed freely but are not physics objects.** They go exactly where you aim horizontally (not snapped to the grid) and rest on the block, floor or walkway below — never on an expando box. Once placed they stay put: they don't fall, slide or get pushed, crew and items pass straight through them, and the blocks under one can't be removed until it's moved. Expando boxes are the physics objects. Loaders still feed whichever machine covers the tile they face.
- A **loader facing out of a recycler** takes the finished resources straight from it. With no loader there, the recycler drops them beside itself.
- **A loader's swing is its cooldown.** The hand grabs a stack, carries it across in half a cycle and delivers only when it arrives (waiting there if the target is full), then swings back before it can grab again. A turret delivery adds the turret's loading wait.
- **Fixed:** pusher beams and loader swings now show for every player (they weren't in the snapshot, so beams never drew).

## Pusher beams, signs and paint (v48)

- **Pusher beams are blocked by the first thing in their path**, a solid tile or an object (item stack, expando box, crew member), and push or pull only that object. Anything sitting in a beam shields what's behind it, which is what item-logic builds (gates, vending and trading machines) rely on. Beams still pass glass, walkways, item nets and ladders.
- **Signs** (Engineering fabricator): a tile showing a short text label above it (up to 80 characters). Crew and the captain click one to edit it; guests can't place signs.
- **Paint blocks** (Engineering fabricator): any colour. Since v77 they paint the ship's background and are no longer solid (see v77). Anyone aboard can click one to pick from a basic palette, a colour picker, or any hex code (`#rrggbb`).
- Both use the game's own sprites (sign, color panel), save with the ship and show on other ships. Recipes (1 iron each) are placeholders.

## Massive battleships and item logic (v47)

- **Ship size up to 80×80 ship tiles**, drednot's own limit (ℵ10+, March 2019: "Ships now have a maximum size of 80x80 blocks"). It was 28×20. `SHIP_LIMITS` in `era.js`.
- **No cap on loaders or pushers** (it was 48 each). Ring-of-RC-turret battleships fed by loaders work: every RC turret fires from the helm.
- **Freeports are bigger** (480×300 world units, from 200×112), so several battleships can berth side by side. Arriving ships get a berth sized to them, clear of other ships and the central dock. You can zoom out further (mouse wheel) to see a whole battleship.
- **The server keeps up with huge ships:**
  - Finding which machine occupies a tile is now an indexed lookup (it scanned every machine).
  - Loaders only look at items near them.
  - An 80×80 battleship with 160 loaders, 75 RC turrets and 300 loose stacks dropped from about 280 ms to under 10 ms a tick.
  - Server CPU (v53): the per-tick and per-snapshot calls go straight to the game's functions (each `vm.runInContext` with a timeout started a watchdog); each ship's snapshot is built and encoded once per pass and shared by everyone aboard, with only each player's own part added; the native physics bridge sends only bodies the game changed (fixtures only when they change) and the solver returns only bodies that moved. A 12-player, 6-ship Freeport went from 3.9 to 1.1 ms per tick; the battleship with 8 crew from 8.4 to 2.2 ms.
  - Snapshots resend a ship's tiles only when they change, and a big ship's machines and turrets as changes only. That ship's snapshot went from 64 KB to about 14 KB.
  - Other ships' live view goes out 10 times a second.
- **Item logic** (gates, sorters, counters, trading rigs built from loaders, pushers, glass and item physics):
  - The server's lag relief no longer merges loose stacks; it only lets resting items sleep, and they wake the moment a pusher or loader acts on them.
  - The automatic tidy-up merge only happens past 1,200 loose stacks in one ship (it was 220).
  - Stacks still merge when they touch, as in drednot.
- **Hosting:** a battleship like this is fine on an ordinary computer or VPS. On Render's free tier (0.1 CPU) one will lag.

## Machines, ammo balance, live ships (v45)

- **Recycler** (3×4, Machine fabricator, 16 iron): click it with a stack in hand, or right-click it with anything in hand — tools included (wrench, shredder, handheld pusher…) — or feed it with a loader; Shift + right-click with the wrench dismantles it. It works on the stack for 3 seconds, then drops half of what the item cost from its bottom-right corner. A handheld pusher comes back as a stationary pusher (ℵ30). Raw resources and starter items are left alone; trash is eaten. Drednot's own recycler returned 80% at ℵ25: change `RECYCLE_RETURN` in `era.js` for that.
- **Loading machines:** nothing is taken in by throwing or dropping it onto a machine. Click the machine with the item in hand, or use a loader: loaders feed fabricators (ingredients only), recyclers, expando boxes, turrets (ammo), ejectors and thrusters (fuel or explosives). A fabricator only accepts the ingredients of what it can make.
- **Automating recyclers:** a loader facing into a recycler feeds it a stack whenever it is idle and drops anything that can't be recycled. A loader beside its bottom-right corner, or a pusher, takes the dropped resources away.
- **Loaders drop what can't go in:** when the object a loader faces will never take the item (a recycler: something that can't be recycled; a fabricator: anything but its ingredients; a turret: anything but its ammo, or a different ammo than it's loaded with; a thruster: anything but fuel or explosives), the loader drops it on the tile it faces, or back on its input side if that tile is solid, and won't pick it up again. When the object only can't take it *yet* (full, or a recycler still working), the loader waits holding it. A loader set to *Require output inventory* never drops: it keeps holding.
- **Comms station** (1×2, Machine fabricator, 8 iron): click it to talk to every ship in the zone. Ordinary chat now stays aboard your own ship (ℵ14). Classic mode: start a chat line with `;` while standing at one.
- **Freeport anchor** (3×3, Engineering fabricator): while one is aboard in a Freeport, the ship can't leave through a portal (ℵ34).
- **Spawn point** (1×1, Engineering fabricator, 8 iron): it starts set to the rank of whoever placed it, and the captain can click it to choose captain, crew or guests. A player joining appears at a random spawn point set to their rank, otherwise at the helm (ℵ14).
- **Ammo** follows the ℵ30 changelog: standard reloads twice as fast as every other type (ℵ10); punch, yank and trash hit as hard as standard (ℵ7/ℵ10); scatter and flak are 5 pellets each, and scatter is strongest up close; loose trash ammo slowly decays (ℵ23). Every round hits rock for 2.25× its damage: standard and punch/yank take 5 hits to break a rock tile, sniper 3, breaker 1.
- **Stacks merge** whenever two stacks of the same item touch (the server's contact mirror only found new contacts when something spawned).
- **Freeport docks**: every edge wall of a Freeport (floor, ceiling and both sides) docks ships, not just the central dock.
- **Other ships are drawn live, in real time**: turret aim and recoil, thruster flames, ammo, doors, fabricators, loaders, pushers, recyclers, loose items, expando boxes and crew, for ships within about 240 world units (`LIVE_RANGE`). It's sent with every snapshot (20 a second) and kept cheap: each ship's live state is encoded once and shared by every viewer, resting loose items are only resent in the once-a-second full list (between those, only items that moved, changed or appeared, plus the ones that vanished), and the client glides items, boxes, crew and turret aim along their velocities between snapshots.
- **Seekers** (Canary) are square — the asset pack's `bot_square`, with a square body — and the fastest bots (top speed 20; blue rammers 13).
- **Standard ammo** does 50 per round (it fires twice as often as every other ammo, so it now matches punch/yank per second); it still mines rock as hard as before (5 rounds). Plain brown Canary rock drops nothing.
- **Picking up loot:** item hatches draw in loot touching any part of the hull (v85; it was within 7 tiles) (nearest to the hatch first), one item every 0.4 s; an item left on a hatch's outlet no longer jams it (the next one stacks onto it or lands a tile further in).
- **Burst and auto turrets** can be manned directly: click one (wrench or empty hand), aim with the mouse, hold to fire; move, jump or press E to let go. Shift+click ejects its ammo. Turret controllers work as before.
- **Player code:** who you are on a server (your ranks and the ships you own) is a code your browser keeps for that web address. A throwaway hosting link changes on every restart, so copy your code from the main menu (Account → Player code → Copy) and, on the new link, paste it under *Use a player code*. Without it you join as a new player.
- **Dev menu (F2, host token):** a searchable grid of every item — click an icon to give it (the Amount box, or one full stack when empty; to the inventory or as an exterior crate), with Clear Filters and a History of the last items given. Modes: **Noclip (Flight)** (fly with WASD/Space, Shift for speed, through walls and out of the hull; per player), **Sandbox Build Mode** (building is instant and doesn't use up the item you hold; per player) and **Ship Noclip** (the hull passes through rocks, bots, loot and other ships; whole ship).
- **Turrets show their ammo by colour:** the X on an RC turret's action box (the arrows on burst and auto turrets) takes the loaded ammo's colour — standard orange, scattershot yellow, punch green, sniper blue, flak red, yank purple, slug white, trash grey — and keeps it after the turret runs dry. The count (`0/16`) sits right beside the box.
- **Placeable machines use their packaged item icons** in the inventory and when dropped (RC, starter RC, burst and auto turrets, turret controller, thrusters, pusher), not the placed sprite.
- New or reloaded ships never appear inside another ship (a second new ship used to land on top of the first).
- Green bots drop a handheld pusher (crafted at the engineering fabricator for 8 flux, as in the 2019 builds). Blue rammers are faster and shove ships back when they hit. Canary iron tiles drop 64 iron.
- The server prints the **dev token** every time it starts. Without `DEV_TOKEN` it makes one on first run and keeps it in `data/dev-token.txt`.
- Hull and rock tiles are cut out of their texture atlas once, fixing thin lines along tile edges in Safari.

## Private ships, rock health, fixes (v43–v44)
- **Public / private ships.** Manage Ship → Ship Settings → *Who can join*. Private ships are hidden from other players' ship lists (and shown as "(private ship)" on the leaderboard); joining needs the **invite link** shown there (`?ship=…&key=…`, copy button). The captain and anyone the captain made crew can always rejoin. *New link* makes a new key and the old link stops working. Opening an invite link joins the ship automatically (classic mode too).
- **World tiles use drednot's HP scale.** Rock, iron, turret ore and flux tiles have 1000 HP; ammo hits world tiles for 2.25× its damage, so standard ammo (225) takes **5 hits** to break a rock tile. Source: the official changelog (ℵ35 cut world tile health by 30% and then 100 HP, leaving 600; standard ammo did 225). Breaker ammo still breaks a tile in one hit (ℵ25).
- **Damaged rock and ore show a health bar** (same style as ship tiles), for every ship in the zone.
- **Shield booster** uses its own item art (the teal octagon with a lightning bolt).
- **Lobby:** the Delete button is a small tab under your ship's card (it used to cover the whole card, so clicking to join deleted the ship).

## Team MOTD (v41)
- Each ship has a message of the day: plain text, up to 1000 characters, saved with the ship.
- It shows in a **Team MOTD** panel in the top-right corner (as in drednot): the title, a **Hide** button, and the message. The captain also gets an **Edit** button that turns the message into a text box with Save / Cancel. Other ranks only read it.
- The panel appears for everyone when they join (if there is a message) and again whenever the captain changes it. After Hide, the **MOTD** button (bottom right) brings it back. It is not part of Manage Ship.
- Classic mode has the same panel at the top of its side column.
- Line breaks are kept; other control characters are removed. It is always shown as text, never as HTML. Changes are written to the ship log.

## Reduced mode and Classic mode (v40)
Neither is ever switched on by itself; the page only offers them.
- **Reduced mode** (slow computers, newer browsers): draws at 60% resolution and 30 frames a second. When a computer looks slow (2 or fewer CPU cores, 2 GB or less memory, or an old operating system) a chooser appears before you start: *Reduced mode* or *Full graphics*. The choice is remembered, and a *Reduced mode* checkbox in the main menu switches it at any time.
- **Classic mode** (very old browsers, back to Internet Explorer 5 on Windows 95/98/2000): open `http://<server>:8080/classic`. Browsers too old for the game (no canvas or WebSockets, or any Internet Explorer) are asked before the page renders whether to go there.
  - The server runs a headless copy of the real game client for each classic player, draws its view, and sends it as JPEG pictures (about 10–16 KB each). **30 frames a second (v42):** each player's client runs in its own worker thread and draws on a steady 30 fps clock, so the game server's main loop is never slowed. The page asks for the next picture the moment one arrives and the server answers with its newest frame; the page is double-buffered so it never flickers, and shows its frame rate under the picture. If a busy server can't draw 30 a second, the worker slows itself down. Each classic player at 30 fps uses about half a CPU core on the server (`CLASSIC_FPS` changes the rate). Key presses and clicks are replayed into that client, so the controls are the same as the full game: WASD/arrows, Space, E, Q, R, 1–5, click to use/build/fire, right-click to dismantle. Enter opens chat.
  - The page around the picture is plain HTML: ship list, shields and zone, the five slots, crew, chat and a simple fabricator panel. It is written in ES3 JavaScript for IE6 (XMLHttpRequest via ActiveX, no JSON).
  - Picture sizes: small (480×300), medium (640×400) and large (800×500); zoom buttons for walking and flying.
  - Classic players share the same world, chat and ships as everyone else.
  - Needs the optional `canvas` package (installed by `npm install`; `scripts/codespace-start.sh` installs it if missing). Without it, classic mode says it is unavailable and everything else still works. Up to 8 classic players at once (`CLASSIC_MAX`).
  - **How to reach it from Windows 2000:** IE6 cannot use modern HTTPS, so it **cannot open the Codespace link**. Run the server on a computer on the same home network with `HOST=0.0.0.0 npm start`, then on the old PC open `http://<that computer's IP>:8080/classic`.
  - **Internet Explorer 5 (v57):** the page sticks to what IE5's JScript 5.0 understands (no `===`, its own UTF-8 URL encoder where `encodeURIComponent` is missing, `Array.push/shift` filled in, `Microsoft.XMLHTTP` as a fallback); if ActiveX is turned off it says how to turn it on.
  - **Frame rate (v57):** the page keeps several picture requests in flight (3, or 2 in IE ≤ 7, which opens only two connections per server) and the server hands each its own newer frame, so the frame rate is no longer capped at one picture per round trip: with 60 ms to the server it's ~30 fps (was 15), with 120 ms ~23 (was ~8).
  - **Manage ship (v57):** the right-hand *Manage ship* box shows the ship name (captains rename it), who can join (public / private) with the invite links for classic and the full game, everyone who's been aboard with their rank (captains set ranks, kick, ban/unban; crew vote-kick guests), and the ship log.
  - **notdred.exe** includes classic mode and listens on your home network too: its window prints `http://<this PC's address>:8080/classic` for old computers in the house (Windows may ask to allow it through the firewall the first time — allow it on private networks).

## Finch I without PvP; hatches only take boxes that touch (v85)
- **Finch I has no PvP again**, by choice: only bots hurt ships there, as from ℵ15 until ℵ28 turned Finch PvP back on. Finch II keeps ℵ28's PvP, and the combat-rating fire-rate penalty (60%) now applies only there. The zone line reads "PvP Disabled."
- **Fixed: ships collecting drop boxes they never touched.** An item hatch used to draw in boxes up to 10 m from the hull (or 9 m from the hatch). Now it takes a box only while the box touches the ship's hull.

## Fabricator queue clicks; the main menu on phones (v84)
- Click a tile in a fabricator's queue to take one of that item off (the last one of that run). If that tile is only the item being made, the job stops and its materials go back into the fabricator's bins. The tiles no longer redraw while a job runs, so clicks always land.
- **Main menu on phones and tablets:** it scrolls with a finger; every button and field is at least 44 px tall and text fields use 16 px text (so iOS doesn't zoom in); the Reduced graphics checkbox is bigger. On phones, once connected the ship list comes first, at the top, with the Server and Account boxes below it.

## Server terminal log (v83)
The server prints a line for everything players do, with the time, the player's name and short id, and the ship and zone:
```
2026-12-10 07:30:09 Alice #56MXiP connected
2026-12-10 07:30:09 Alice #56MXiP joined the ship. {Logger · Freeport I}
2026-12-10 07:30:11 Alice #56MXiP clicked (3,2) holding Block {Logger · Freeport I}
2026-12-10 07:30:11 Alice #56MXiP built Block at (3,2) {Logger · Freeport I}
2026-12-10 07:30:12 Alice #56MXiP dismantled Block at (3,2) {Logger · Freeport I}
2026-12-10 07:30:13 Alice #56MXiP: hello there {Logger · Freeport I}
2026-12-10 07:30:13 Alice #56MXiP disconnected (was on Logger)
```
- Connects and disconnects, joining and leaving ships, everything in the ship logs (ranks, kicks, bans, MOTD, saves, zone moves, despawns), and chat.
- Every action aboard except movement: clicks and right-clicks (with the cell and the item held), slot changes, builds and dismantles, fabricator queues, items picked up and put down (`carried +16 Iron`), taking and leaving the helm, the ship changing zone, dev menu use.
- On the Linode: `sudo journalctl -u notdred -f` shows it live. Set `QUIET_LOG=1` to turn it off.

## Ladders, fabricator queue, text (v81)
- **Where ships come back (v82):** a ship loaded again from the ship list comes back in the Freeport it was in, or the Freeport tied to the zone it was in (Finch I → Freeport I, Finch II → Freeport II, Sparrow I, The Pits and Canary → Freeport III), never Freeport I by default. A new test checks this after unloading, after the derelict return, and after a server restart.
- **Ladders (v82):** touch a ladder and press W or S to take hold. Then you are locked to its centre: A / D do nothing, W / S climb, and Space is the only way off (carried the way you hold A or D). Walking, falling or jumping into a ladder does nothing by itself. The page now follows the server's ladder column, so it no longer pulls you sideways on a ladder.
- **Fabricator queue as in the game:** runs of the same item share one tile with a count ("6x"), the item being made first with its progress along the bottom; hover a tile for the item's name. The line under it says what is being made and how long is left.
- **No more spilling text:** hotbar slots show the item and its count (the name is on hover and in the hint), so long names like "Engineering fabricator" no longer spill out of the slot; recipe names wrap inside their tiles; the rank badge in the crew list no longer smears past its edge; the minimap's PvP label is short ("PVP · FIRE −60%").

## Fixes (v80)
- **Fixed: fabricators showing a job that was already finished.** The server leaves a finished job out of its updates, and the page kept the last one it had, so the fabricator window (and the fabricator's lights) showed an item still in progress after it had come out, and the queue looked stuck. The page now clears anything the server no longer sends, for every machine.

## Bigger mission zones; mission zones on the Sparrow side (v79)
- **Each Freeport belongs to one zone:** Freeport I ↔ Finch I, Freeport II ↔ Finch II, Freeport III ↔ Sparrow I. The Pits and Canary open off Sparrow I, so their exits lead to Sparrow I and Freeport III, and ships still inside when a mission closes go to Freeport III (they used to go to Freeport I).
- **Mission zones are built twice as big again (`MISSION_SCALE` = 6)** so several 80×80 ships fit at once. The Pits: a 1460 × 336 m hall over three holes 144–240 m wide (bigger boulders to match). Canary: a 400 m square of rock inside a 256 m open ring, three of the biggest ships side by side. Bot counts doubled for the space (The Pits 24 red + 24 blue, Canary 16 red); Canary's square bots grow with the rock.
- The Pits no longer keep hundreds of metres of solid wall above the hall (`hallTop`), and boulders are placed only inside the holes, so loading The Pits takes about half a second (about as long as Finch I).

## Matched to the changelog (v78)
Every rule below now follows drednot.io's changelog as it stood at ℵ30 (5 September 2019). Where the changelog gives no number, the value stays marked PLACEHOLDER in `era.js`. Features added after ℵ30 follow the entry that added them. This replaces several rules from earlier versions of this clone.
- **Zones:** PvP in both Finch zones (ℵ28), with the combat-rating fire-rate penalty in Finch (ℵ27++/ℵ30). No silver bots; red bots take their places. New ships start in Finch I or II (ℵ17). No timed zone reset; regeneration at 90% destroyed or +5% open tiles (ℵ25/ℵ25+). Missions last 15 minutes (ℵ33); Canary no longer runs 3 hours or ends early.
- **Building:** blocks go up and come down in 0.2 seconds, other objects in 1 second, and resizing takes 1 second (ℵ29+). Dismantling with the wrench is now timed too. 32 signs per ship (ℵ30). Minimum ship size 4×4 (ℵ16). Paint blocks are now called colored panels (ℵ31).
- **Combat:** standard ammo does 100 a round (breaker is "twice standard", ℵ14; punch, yank and trash do "the same damage as standard"). Turret controllers work two turrets (ℵ21). Burst turrets hold 16 rounds, like every turret (32 came in ℵ33). Critical ships: the 33% hit chance, 10% deletion, starter immunity and halved thrust described above; no towing (ℵ26).
- **Loot:** green bots drop flux instead of a handheld pusher (ℵ30); no golden shredder drops or recipe (ℵ19); red bots drop iron and explosives; rare turret drops from blue and red bots (ℵ19/ℵ28); drop boxes have 300 HP and despawn in 10 minutes (ℵ25). The recycler returns 80% (ℵ25), and a handheld pusher recycles into flux (ℵ30).
- **Other:** empty ships leave after 30 seconds in safe zones, 5 minutes elsewhere (ℵ16). Loose items inside ships are capped at 30 m/s (ℵ16+).
- Server setting for hosts and tests: `NEW_SHIP_ZONE=freeport` starts new ships in Freeport I instead.
- The C++ core on the `cpp-core` branch still has the old rules; it needs the same changes before it replaces the JavaScript.

## Paint is the background; plainer screens (v77)
- **Paint blocks paint the ship's background.** A painted cell is a flat colour on the back layer, with no block sprite on it. It isn't solid: crew, items and beams pass through it, and a ladder, walkway, block or machine can stand on a painted cell. Dismantling takes off whatever stands on the cell first, then the paint. Paint is saved, restored and shown to other ships as before. Shrinking the ship across painted cells still asks you to clear them first.
- **Plainer screens.** Fewer words everywhere: no emoji icons, no taglines, short dialog text, a short Controls list, and plain labels (Inventory, Dev, Unstuck, Graphics). Zone lines are short (Safe Zone. Weapons Disabled. / Weapons Enabled. / PvP Enabled.). The helm hint only shows when it helps, and the MOTD panel stays hidden until the captain writes one.
- **Crew list moved to the top left**, so it no longer covers the zone line; on phones it sits under the Menu button.
- Touch buttons are plain gray.

## Fixes (v76)
- **Fixed: invisible stacks you get stuck on.** A player who joined a ship with loose cargo aboard kept a hidden, solid copy of every stack on their own page: the first snapshot lists the stacks plainly, the next ones send them by id, and the page made them again without removing the first copies. You couldn't see them, but your character walked into them and got stuck (the server then pulled you back). The page now removes the copies; zone loot had the same problem and gets the same fix.
- **Fixed: fabricators refused on blocks right under the roof.** A fabricator (2×3) fits any space exactly three tiles tall again. It is set 0.01 above what it stands on, so in a space reaching the roof its top poked 0.01 into the roof and the whole spot was refused. The same goes for the other free-standing machines.

## Phones and tablets (v75)
- **Touch controls switch on by themselves** when the page finds a touch screen as the main pointer (phones, tablets, iPads). Desktops and touch-screen laptops with a mouse keep the normal page; the main menu offers *Use touch controls* on a touch-screen laptop, the in-game menu offers *Mouse & keyboard* on a phone, and `?touch=1` / `?touch=0` forces either.
- **Left stick:** walk, climb ladders (up/down), thrust at the helm. **Jump** (hold for height; *Brake* at the helm), **Drop** (*Portal* at the helm), **⟳** rotate, **Bag**, **Shift** (stays on until tapped again: split stacks, eject ammo, queue 8), **Chat**, **War** (hold: scoreboard in PvP zones), **Leave** (at the helm or a turret).
- **Fingers on the ship are the mouse:** tap uses, builds or picks up what's under your finger where you lift it (slide first to line up the build preview); hold still for a right click (dismantle, hatch filters, recycle); at the helm, on a turret or with a pusher the click happens on touch and lasts while you hold. Two fingers pinch to zoom.
- **Hotbar:** tap a slot to select it; hold a slot, then tap another, to move the stack (Shift on: half).
- **☰ menu:** ship list, move helm, vessel info, full screen (Android, iPad), save/export, manage ship, leave. The minimap moves to the top-right corner; hints say *tap* instead of *click*. Phones held upright work too (the hotbar takes the bottom row), but sideways shows more of the world.
- The controls only press the game's own keys and mouse buttons, so everything plays exactly as with a keyboard and mouse. `tests/v75-touch-e2e.cjs` drives a phone and a desktop in a real browser.

## Multithreaded server, nightly backups, objects that stop flickering (v74)
- **The server simulates on several threads.** The game world is split into *shards*, each a worker thread with its own zones: their shared worlds and every ship in them. The shards step in parallel; the main thread keeps the connections, accounts, ship records and files. Zones are grouped so a combat zone shares a thread with the Freeport its ships are towed to (Finch I with Freeport, Sparrow I with Freeport III, Finch II with Freeport II, the mission zones with the server-wide mission schedule).
  - A ship that flies into a zone on another thread moves there with its crew (positions, items, selected slot), cargo, machines, score and damage. Nobody is dropped, and inputs sent while it moves are passed on.
  - `WORKERS` sets the number of threads (up to 8). By default it is one less than the number of CPU cores, so the main thread keeps one for networking. With `WORKERS=0` (the default on a one-core machine) a single shard runs inside the main process.
  - A thread that crashes is restarted. Its ships go back to their last save and their crews to the ship list; the rest of the server carries on.
  - `/health` shows `workers`, `cores` and each shard's zones, ship count and tick time. In the server console, `shards()` lists them.
  - Each thread generates its zones' layouts when it starts, so the first ship into a zone no longer stalls everyone for half a second.
- **Nightly backups of `data/`.** At 03:00 server time (`BACKUP_HOUR`), the server saves every loaded ship and copies `data/` into `backups/<date-time>/` next to it (`BACKUP_DIR`). It keeps the last 14 copies (`BACKUP_KEEP`); `/health` shows the last one.
  - To restore: stop the server (`sudo systemctl stop notdred`), copy the files from the chosen `backups/<date-time>/` folder back into `data/`, then start it again.
- **Fixed: loose objects flickering, disappearing or showing twice.**
  - Every change to a ship's layout (a block built or broken, an embiggener strip, a zone change) rebuilds the page's physics worlds. The page kept the loose items and loot from the dropped worlds, and removing one later through the new world deleted some *other* body's collision entry. Objects blinked out, fell through things or showed as stray copies. They are now remade in the new worlds where they were.
  - Other ships' loose items were sent as one set of changes shared by every viewer, but each viewer only gets them every other update. Anyone who skipped one kept ghost copies of stacks that had moved or merged, or lost stacks until the next full list. Each viewer now gets the changes since *its own* last update.
  - With the WebGL renderer, a canvas the game draws on again (the minimap's rock layer) kept showing the first picture it uploaded. It is now uploaded again whenever it changes.

## Cargo that stays put, embiggener strips with a crew (v73)
- **Loose items and zone loot sit exactly where the server has them.** Since v72 only moving stacks are re-sent, and the page's own physics was still running on every stack in between, so stacks drifted, fell or got bumped and then snapped back into each other. On the page they are now kinematic: placed where the server says and moved along the server's velocity between updates. Your crew member still stands on them and bumps into them.
- **Fixed: crew falling through the hull after an embiggener or shrinker strip.** Inserting or removing a strip rebuilds the ship's physics from its saved state, and only the crew member using the tool came along. Everyone else stayed in the old, discarded world: frozen, not shifted with the strip, and shown by their own page standing inside the new tiles. Every crew member now gets a body in the rebuilt ship, shifted with the strip, and your page jumps to the server's position whenever the ship changes size. The discarded native physics worlds are freed too (they used to stay in memory).
- Only a body resting on something is put to sleep by the still-group rule, so nothing can be frozen hovering in mid-air.

## Battle damage on everything, floor loot, sleeping cargo (v72)
- **Every placed piece takes damage and shows it:** blocks, walkways, ladders, nets, hatches, loaders, machines, fabricators, and turrets and thrusters. Starter items too: they used to be immune (ℵ26) and now break and drop like everything else. Damage is drawn as the original's cracks and holes on whatever the piece looks like, and other players see it on your ship.
- **Each piece has its own health** (era.js `ITEM_HP`): a block 100, a ladder 50, a walkway 60, glass 40, a turret 120 (burst/auto 150), a thruster 80, a fabricator or recycler 250, an anchor 300… One round takes the same amount off anything, so light pieces go first. Hovering a piece shows its health (e.g. `Walkway · 36 / 60 HP`).
- **Fixed: rounds passing straight through critical ships.** In the shared zone a ship's shape includes its turrets and thrusters, so a round could meet it a couple of tiles outside the hull; it was then treated as already gone and ignored that ship completely. Rounds now carry on into the hull, and strike turrets and thrusters in their path (only beyond the hull's outer face).
- **Fixed: ships not picking up loot from the floor.** In the shared zone the hatch's reach was measured around a default-sized ship rather than the actual hull, so big ships only collected loot near their middle, and the line of sight was checked toward the ship's centre (rock under the hull hid loot right beside it). Reach now follows the real hull outline and sight goes to its nearest point. Bots also use the real hull for contact and reach now.
- **Green scouts are about twice as fast**, and **punch and yank rounds shove twice as hard**.
- **Several ships open at once:** each browser tab can be on a different ship with the same saved login. Opening a ship that is already open in another of your windows takes it over there; your other ships stay open.
- **Lots of loose cargo without lag.** A resting pile of 700 stacks used to cost a ship about 10 ms every tick and 50–80 KB in every snapshot. Three things kept piles awake forever: a crew member's position was re-applied every tick (which wakes it and everything it touches); Box2D's bullet collision pass restarted the sleep timer of awake bodies; and Box2D won't sleep a crowded pile whose overlaps never fully resolve. Now groups of touching bodies that have all been still for a second are put to sleep together (anything that touches them wakes them as usual), and resting stacks are skipped by merging, safety checks and the physics bridge. Loose items and zone loot go to each player as changes only: the full list on joining and every two seconds, otherwise only what moved, appeared or went away. A settled 700-stack ship now costs about 1 ms a tick and a few hundred bytes per snapshot.

## Freeport harbour, PvP wars and load testing (v69 nice)
- **Freeport is a square harbour** with cut corners and four I-shaped piers in a 2×2 grid (DOCK A–D). Ships berth flush against any face: the top or underside of a pier's bars, either side of its stem, or the harbour walls. The portal to the combat zone is the original one in the open water in the middle. The minimap matches the original's: 1–5 across the top, A–E down the side, piers in grey, ships as yellow squares sized to their hull, you as a white diamond.
- **Ships spawn at a random free spot in a Freeport, never docked:** a new ship, a ship loaded from the ship list (a dock it was saved at is not restored), and a ship towed home. A ship left in a Freeport spawns in that Freeport; one left in a combat zone spawns in the Freeport tied to that zone (Finch I → Freeport I, Finch II → Freeport II, Sparrow I → Freeport III).
- **PvP wars.** Every combat zone with PvP (Sparrow I, Finch II, The Pits, Canary) keeps a war record: damage each ship dealt to other ships (only what the shields actually lost), **disables** (the hit that took a ship's shields to 0) and **kills** (a ship towed home after staying critical, credited to the last ship that hit it), plus deaths. Your own shots never count, and a ship that leaves the zone takes no pending credit with it. Disables and kills appear in a **kill feed** under your vessel panel; **hold Tab** for the scoreboard. A war lasts as long as its map and starts over when the zone regenerates (and with each mission).
- **Interest management.** Players get other ships in full (hull, crew, machines, what's happening aboard) within 300 m, the hull only out to 520 m, and beyond that a compact minimap entry five times a second. Crew and machines of other ships come ten times a second (positions still twenty). The server builds that detail only for ships someone else can see. Set `VIEW_RANGE` / `DETAIL_RANGE` / `LIVE_RANGE` to change the distances. `/health` now also shows the server's outgoing bandwidth (`last10s.egressKBps`) and ships per zone.
- **Load test:** `npm run loadtest` (or `node tools/loadtest.cjs`) starts a private copy of the server with throwaway data, then simulated captains fly and fight in Sparrow I (steering toward the nearest ship and firing their RCs) while their crews walk and jump aboard. Some ships keep going through Freeport's portal and coming back, and critical ships are towed home after a few seconds so kills happen. It reports server tick time (average, worst, % of ticks it fell behind), CPU and memory, snapshots per second, size and bandwidth per player, snapshot gaps and ping, and the war totals. `--ramp 8,16,32,48` grows the fight in stages and tells you where this machine starts to struggle; `--ships`, `--crew`, `--seconds`, `--zone`, `--json` and `--help` are there too. Run it on your Linode to see what it can carry (it uses a separate port and folder, so your real server and ships are untouched).
- **Less lag under load:** a player whose connection falls behind now gets fewer, fresh snapshots instead of a queue of old ones (it used to allow up to 2 MB, about nine seconds, which also starved pings and could get busy players disconnected); `SNAPSHOT_BACKLOG` sets the limit (96 KB). The server also stopped asking each ship's sandbox for its zone through a timed `vm` call (about a tenth of a busy server's time), skips the per-ship contact pass outside Freeports (the zone simulation already has every collision; another tenth), and works out a zone map's portal spots once per map instead of once per arriving ship. In the load test that roughly halved the server's time per tick (16 ships: 12.8 → 6 ms).
- **Clicks on a moving ship land where you clicked:** the page now also sends the cursor in your ship's own coordinates, as you see the ship, and the server uses that. World coordinates alone missed by the ship's speed × the delay, so building, using machines or leaving the helm while moving could hit the wrong tile. The camera also jumps straight to your ship after a spawn, portal or tow instead of gliding across the zone.
- **Fixed:** loose items resting on a loader were treated as stuck inside it and "rescued" into the nearest open spot — sometimes inside an expando box, which squeezed them out through the hull floor and lost them to the zone. Cargo also can no longer be crushed out through solid hull at all; it only leaves through a hole.
- **Expando boxes:** the centre slot is drawn over the X, so the X lines stop at its rim.

## Building, expando boxes and zones for big ships (v66)
- **One set of building rules** for the preview, your click and the server: every piece has a footprint (doors 1×2, anchors 3×3, the helm 2×2, fabricators 2×3, turrets 3 hull tiles…) and can only go where every tile of it is free — inside the hull, no block or tile, not the helm, not under an expando box or a machine (even one overlapping a tile only partly), no loose item or player in the way of a solid piece. Before, blocks could be built inside expando boxes, boxes over fabricators, doors with their second tile in a box, and so on.
- **Reach:** a build is in reach if any of five lines from you into the tile (its centre or near its corners) is clear, so a line that only grazes a neighbouring tile's corner no longer refuses a build you can plainly see.
- **Preview:** every placeable piece (doors, glass, paint, signs, spawn points, anchors included) is drawn centred under the cursor, snapped to where it would go, with its whole footprint tinted **green** when it can be built there and **red** when it can't (clicking says why). The green hover outline covers the whole object (doors, machines, anchors).
- **Expando boxes hold one item type.** A different item is refused (a click says what the box holds; a loader sets the stack down instead — on the tile it faces, else on top of itself, else behind it, never inside a box). A box grows evenly in every direction when there's room; a blocked side (floor, wall, tile, box, machine) makes it grow the other way — up off the floor, away from a wall, diagonally out of a corner.
- **Zones fit 80×80 ships.** Finch I/II and Sparrow I are generated 3× bigger (the same caverns, sampled finer, so rock stays 4 m tiles; Finch I is now ~1400 × 800 m) and every reachable open space fits an 84 × 84 m footprint; The Pits is laid out 3× bigger with bigger boulders; Canary's open ring is 24 tiles (96 m). Bot counts doubled (green stays 2). Saved zone progress from the old, smaller maps starts over. The minimap's rock is drawn once and reused, and each map's tile list is computed once and shared by every ship in the zone (arriving in a zone takes ~70–90 ms on the server; the first ship after a restart ~0.4 s while the map is made).

## WebGL graphics (v65)
- **The game is drawn with WebGL (the graphics card)** when the browser supports it, instead of the plain 2D canvas. `dist/modules/webgl2d.js` speaks the same drawing calls the game already uses (transforms, images, rectangles, lines, arcs, text, the multiply blend for paint, clipping for health bars and fabricator windows, the hover brightness), so every drawing function works unchanged; it batches everything into textured triangles, keeps each sprite, cached tile and distinct piece of text as a texture, and draws pixel art with nearest-neighbour filtering. A test draws the same scene both ways and requires the pictures to match (they differ by about 1/255).
- **Graphics: WebGL / 2D** button (bottom right) switches this browser between the two (remembered; reloads the page). `?renderer=2d` in the address forces the 2D canvas. Browsers without WebGL, and classic mode, use the 2D canvas automatically; if the graphics card drops WebGL and doesn't restore it within 4 seconds, the page switches itself to 2D.

## Faster, smaller, harder to abuse (v64)
- **Shared-zone physics runs in C++** (native Box2D), like ship interiors. The bridge between the game and the native engine now passes each step's body positions and forces as plain numbers instead of ~10 KB of JSON text (parsing that text used to cost several times the physics itself); text is only sent when bodies or shapes change. Interiors use the faster bridge too.
- **Updates are about 11× smaller on the wire** (measured in Sparrow I: 104 KB/s per player → 9 KB/s): tiles and turrets are now sent only when they change for every ship (not just big ones), bots go out compact, and WebSocket compression is on (fast level-1; about 5% of one core for 10 players; `NOTDRED_DEFLATE=0` turns it off).
- **Lighter server:** bots far from every ship decide every 6th step (holding their heading in between); the once-a-minute save skips ships that haven't changed (each is still written at least every 10 minutes, and every other save always writes).
- **Quiet abuse limits** (nothing a normal player notices): over 90 messages a second are dropped with one notice, and a connection still flooding past 400 a second is closed; messages over 64 KB are refused except ship imports and dev live code; the host token is compared in constant time and 5 wrong guesses lock that address out for 10 minutes (the real visitor address, also behind Cloudflare); at most 6 new ships per player per 10 minutes and 30 joins a minute; the server warns about a host token shorter than 12 characters.
- **End-to-end test** (`tests/v64-e2e.cjs`): a real server and a real browser build, fly, load and fire, and check that rounds expire, nothing freezes and the page throws nothing. It's skipped where Playwright isn't installed.

## Dev live code; smooth noclip (v63)
- **Live code** (dev menu, host token only): type JavaScript and run it in **this ship** (the server's simulation of your ship, as you: `me`, `player`, your inventory), in **this zone** (the shared zone: bots, rock, loot, every ship's hull), or on **my screen only**. The result (or the error) shows under the box. It runs with the game's own functions — `giveItem('iron',16)`, `spawnItem(...)`, `addBlock(x,y)`, `toastAll('hi')`, `allBots()`, `spawnBot(...)`, `addWorldLoot(...)`…
  - `devTick = dt => {…}` runs every tick until you set `devTick = null` (or it throws).
  - `devDraw = [{type:'circle', x, y, r, color}, {type:'rect', x, y, w, h, fill:true}, {type:'line', x, y, x2, y2, width}, {type:'text', x, y, text, size}]` is drawn for everyone aboard — in tile coordinates inside the ship by default, or `space:'world'` (the default for zone code). *Clear drawings* empties it and stops `devTick`.
  - Each run is stopped after 1 s and each `devTick` after 100 ms, so a mistake can't freeze the server. Every run is logged in the server window.
- **Dev noclip no longer rubber-bands.** The page now predicts noclip flight the way the server does it (no collisions or gravity, WASD/Space at 12 m/s, Shift for double), and the server no longer pulls a noclipping player back inside the hull every tick. Flying through the ship and out: 0 snaps (was 12).
- **Fix: frozen bullets.** Holding fire on a manned auto/burst turret or a turret controller also ran the firing code in your own page, which made copies of the rounds that never moved (only the server moves rounds) and took ammo off the turret on your screen only. A connected page now never fires or draws rounds of its own; the server's rounds are the only ones shown.
- **Finch I has no PvP** (ships still fight bots there); Canary, Sparrow I and The Pits do. Silver (iron) bots: Finch II only, as before.

## No reaching through walls; fabricators set items down (v62)
- **Nothing is used through a solid tile.** Building and dismantling already checked this; now so do the settings windows (doors, pushers, loaders, item hatches, signs, paint, spawn points, comms) and fabricators: the browser won't open them (*A solid tile blocks your reach.*) and the server refuses changes sent anyway.
- **Fabricators no longer fling what they make.** Each finished item is set down, at rest, at the fabricator's item doors (the little hatch at its bottom left). A matching stack already sitting there is topped up; if something else is in the way (or the stack is full) the finished job waits until the doors are clear (*Done — take the finished item from the fabricator's doors to continue*). Items still fall through walkways, so a fabricator standing on walkways drops them to the floor below.

## Every round hurts ships; stronger thrusters (v61)
- **Ships can shoot each other** in Sparrow I, The Pits and now Canary (Finch II keeps its shooter-size rule). **Finch I stays PvP-free** — ships only fight bots there. Safe zones still have weapons off.
- **You can hit your own ship.** A round can't hit your hull on its way out, but once it has cleared your ship it's live: a sniper round ricocheting back off rock, or a slow slug your ship flies into, does its full damage to you (any combat zone). The toast says *Hit by your own shot!*; it scores nothing.
- Flak fragments now remember who fired them (they used to count as nobody's, so their PvP hits had no shooter).
- **Thrusters push 1.5× harder:** starter 1350 N, fuel 2400 N, explosives 1650 N (`THRUSTER_FORCE` in `era.js`). The starting ship's top speed goes from about 30 to about 45 m/s; there is no speed cap, so bigger ships with more thrusters go as fast as their thrust allows.

## Smooth tile surfaces and slow hosts (v60)
- **No more catching on tile seams.** Every interior tile used to collide as its own 1×1 box, and Box2D bodies sliding across the joint between two boxes catch on the corner ("ghost collisions"): players hopped while running over blocks, cargo snagged in pusher streams, and the ladder stuck. Now each connected patch of tiles of the same kind (blocks and hull, walkways, nets, glass) collides through **one smooth outline** (a chain loop), rebuilt whenever tiles are built, removed or destroyed. The tile boxes are still there for building, damage and every lookup, they just don't collide. Wedges and doors keep their own shapes.
- **Rubber banding on busy hosts.** When the hosting computer can't keep up, the server runs its world slower than real time; the page used to keep predicting (and playing back) at full speed, so ships ran ahead and were dragged back over and over. The page now measures how fast the server's clock is actually running and paces the pilot's prediction and everyone's playback to it. With a server at ~60% speed, a crewmate's view went from juddering in 33 of 52 half-second windows to 3 of 47.
- **No ship speed limit:** a ship's top speed comes only from physics — its thrusters (how many, which way they face) against its mass and drag. (There used to be a hidden 60 m/s cap.)

## Turret waves (v59)
- **Turrets fire in a very fast wave** instead of all on the same frame: when several RC turrets fire on one click, or a turret controller fires its burst/auto turrets, they go off one after another 0.03 s apart (the whole volley always within a quarter second), sweeping across the ship at right angles to the shot. Each turret keeps the point you aimed at and turns to it when its turn comes. Rate of fire and damage are unchanged.

## Smooth ships and punch (v58)
- **No more rubber banding** for crew who aren't piloting, and for other ships: they're drawn on the server's own tick timeline, smoothly curved between snapshots and a little behind real time (80–300 ms, adapting to the connection's jitter), instead of chasing a guessed position that jumped with every late packet. The pilot still predicts the ship as before.
- **Punch ammo** shoves bots hard (about 30 m/s; they slide ~15 m), **yank** pulls them back toward you. Standard ammo barely moves them.
- **Green bots' punch shots knock your ship** again where you can feel it: the shared zone already pushed the hull, but the pilot's screen eased into it over a second. Each knock is now sent to the crew and the pilot's ship takes it at once.

- **No rubber banding at top speed (pilot):** the pilot's predicted ship eases out small disagreements with the server (a brush with rock or a bot it saw a little differently) instead of snapping back, with more slack the faster it goes; and dev *ship noclip* now applies on the pilot's screen too (before, the predicted hull kept hitting rock and snapping forward every few frames).
- **Slug ammo:** a heavy, very slow shell (400 damage, 38 m/s, 4.5 s range) that mines a rock tile in **two** hits. Made at the munitions fabricator (2 iron + 2 explosives → 2 rounds), reload 2× like the other special ammo. **Breaker ammo stays** (one hit per tile) and now has its own icon from the game art (`item-ammo_b_slug`); slug uses `item-ammo_slug`.

## Building permissions and doors (v39)
- **Every rank can build and dismantle tiles** (captain, crew and guests). Guests still cannot take the helm, use fabricators or machines, set hatches or use portals. Dismantling needs a wrench (crafted for 4 iron at a fabricator; only the captain spawns with one).
- **Doors** are built by the captain only. They're crafted for 4 iron at the starter or engineering fabricator and stand 1 wide × 2 tall, drawn with the original door frame and panel art.
  - The captain clicks a door (empty hand or wrench) to choose who may walk through: **Captain only** (blue panels), **Crew and captain** (yellow, the default) or **Everyone** (grey). Shift+click or right-click with a wrench dismantles it.
  - Anyone not allowed bumps into it like a wall; allowed players walk straight through, and the panels slide open as they come near. A promotion or demotion takes effect at once. Doors always stop loose items. The setting is saved with the ship.
- Fix: crew members after the first one used a square collision box that caught on the seams between floor tiles (they got stuck walking past the helm). Everyone now uses the same chamfered body.

## Manage Ship: crew control and log (v35)
- The **Manage Ship** button (bottom right) opens two tabs.
  - **Ship Settings**: the ship's name and the rename button (captain only, once per hour), export, and the current zone.
  - **Crew Control & Log**: the ship's log on the left, and a list of everyone who has ever been aboard on the right.
- **Log**: when the ship was loaded and saved (`[EMPTY SHIP] saved the ship.` when the last person leaves), who joined and left (with a timestamp), who took the helm, zone changes ("teleported the ship to Finch I"), empty ships sent home, rank changes and kicks. It keeps the last 300 entries and is saved with the ship.
- **Crew Control**: whether each person is online, a short account id (like `#5ouTVB`), their name, *Ship Owner*, what they are carrying (people aboard), total play time on this ship, and rank. Has search and refresh.
  - The captain can set anyone on the list to Crew or Guest, even when they are offline; it applies the next time they join. The captain can also kick people who are aboard.
- Spawn kit (v38): only the captain spawns with a wrench; crew and guests start empty-handed. The wrench leaves with the captain instead of being dropped aboard.
- Rank colours (v37): captain blue, crew yellow, guest grey — in chat, the log, the crew badge and the crew list.
- **Bans (v36):** the captain can ban anyone on the list, aboard or offline. A banned account is removed at once and cannot join the ship until the captain unbans it (Unban button on the same row). Bans are saved with the ship.
- **Vote kick (v36):** crew members get a *Vote kick (n/needed)* button on guests who are aboard. A guest is kicked when more than half of the crew and captain aboard have voted (with 3 aboard, 2 votes). Guests can't vote, crew can't be vote-kicked, and votes lapse after 90 seconds. A vote-kicked guest can't rejoin for 5 minutes. Votes and their result are announced to the ship and logged.

## Ranks and chat (v28)

- **Ranks:**
  - The ship's owner is **captain**.
  - Everyone aboard can do everything (build and dismantle, place doors and spawn points, fly, man turrets, craft, configure machines, use portals, paint), with these exceptions.
  - **Captain only:** editing doors and spawn points, renaming the ship, the Team MOTD, setting ranks, kicking and banning, and spawning with a wrench.
  - **Crew** can vote-kick guests.
  - **Guests** can't place or edit signs and can't take part in moderation.
  - A door or spawn point starts out set to the rank of whoever placed it.
  - The captain makes a player **crew** or back to guest from the crew list. Ranks are stored per player per ship, and the server checks every action.
- **Chat:** press **Enter**, type, then Enter to send (Esc cancels). Your own crew sees it with your rank and ship name; other ships hear you only through a comms station (v45). Messages are plain text, up to 200 characters, at most one every 0.6 s.

## New 2019 content (v28)

- **Silica crystals** (came with flux in ℵ30) drop from Canary seekers.
  - One silica crafts two **glass blocks** (engineering fabricator).
  - Glass is icy: cargo slides across it and crew skid. Pusher beams pass through it.
  - Both pushers now need 2 silica as well as flux.
- **Canary seekers:** some rock tiles are dormant seekers (the sleeping-face tile). Shoot one and it wakes as a live bot that hunts the nearest ship. Killing it drops 4 silica. Seekers never respawn.
- **The Pits** (“Buried treasure”) is a pit, not caves:
  - A big hall walled with hazard stripes, where ships arrive and the portals and LOOT ↓ signs are.
  - Three separate holes below the hall, each under its own LOOT ↓ sign. They are walled off from each other and fan out as they rise, widening toward the hall.
  - Each hole has its own loot room at the bottom: diamond turret ore, green flux blocks, and rock where treasure blocks appear. Treasure blocks are dealt out to the three holes in turn, so every hole gets its share.
  - The holes are packed with round boulders of many sizes that settle under gravity.
  - Get boulders out with **yank** ammo, which drags a boulder toward the shooter. Shoot your way back up with **punch** ammo, which shoves boulders away. Ordinary rounds barely move them.
  - Hazard walls cannot be shot through or mined.
- **Silver bots** are shooters found only in Finch II and Sparrow I. They drop iron.
- **Turret ore** drops an RC, a burst or an auto turret with equal odds.
- **Burst and auto turrets.** They are fired through a **turret controller**, crafted at the machine fabricator for 8 iron.
  - The controller is a hull attachment: it goes in a hull wall like a turret, never inside the ship.
  - It works the burst/auto turrets **in its own wall**, up to 4 of them; more turrets on that wall need another controller. Each controller shows how many turrets it is working.
  - Stand next to it inside the ship and press E to man it; the mouse then aims those turrets.
  - A **burst turret** fires 4 rounds per click and holds 32.
  - An **auto turret** keeps firing while the button is held.
  - RC turrets are still fired from the helm.
  - Moving or pressing E again leaves the controller.

## Multiplayer responsiveness (v27)

- **Client-side prediction.** Your own player, and your ship while you pilot it, move the instant you press a key, using the same controller and physics as the server. The server's position then corrects small differences gently, and snaps only past 1.5 tiles (5 for ships). Measured through a proxy adding 100 ms each way: about 60–80 ms from key to movement, the same as with no delay. Before this it was about 180 ms even on the same machine.
- **Instant input.** Inputs are sent the moment a key changes, plus a 50 ms heartbeat. A ping every 2 s measures the round trip so other movement can be shown at its true present position.
- **20 snapshots a second** (was 10).
- **Ship mass is set on load.** Before, it was only updated when travelling or resizing, so a freshly loaded ship (and every client's copy of it) was lighter and handled differently.

## Ships: names, leaderboard

- A new ship with no name gets a random two-word name.
- To rename, click the ship name in the top-left panel. Renames are captain-only on a server and allowed once per hour (ℵ26).
- Press **/** for the leaderboard. Points come from:
  - rock, ore and treasure mined;
  - bot kills;
  - PvP damage;
  - entering missions.
- The server ranks every stored ship.

## Balance, shields and machines (v25)

All numbers are in `era.js`.

- **Damage.** Standard ammo deals 100 and punch ammo 50 plus knockback; each loaded RC shot makes 4 rounds. Rock takes damage/100 per hit. Damage to ship tiles is scaled by `TILE_DAMAGE_FACTOR`.
- **Bots.** Red bots fire 3-shot volleys every 7 s, green bots every 5 s, with a narrow 0.03 rad spread. Bots only fire when they can see you. Blue rammers do contact damage with their saw.
- **Projectiles.** Every round has a long tinted trail made from the pack's `thruster_gradient` and `gradient_circle` sprites.
- **Shields.** Ships have 1000 shield points plus 100 per expansion. Shields regenerate 15/s, starting 4 s after the last hit, and 12× faster in a Freeport. A shield booster takes 2 s to use and restores 500.
- **Fabricators (ℵ18).** There are five kinds:
  - **Starter:** basics.
  - **Engineering:** tools and ship parts.
  - **Machine:** loaders, pushers, hatches, ejectors.
  - **Munitions:** ammo, explosives, boosters.
  - **Legacy:** crafts every fabricator.

  The recipes for each kind are in `FABRICATORS`. A wrench returns the fabricator of the right kind.
- **Loaders.** A loader moves one stack every 1.5 s, from the tile behind its arrow to the tile in front; press R to rotate. Loading a turret takes 6 s. It takes from loose items or expando boxes. It delivers into a fabricator, box, turret or ejector, or onto the floor.
- **Machine settings.** Right-click a loader, stationary pusher or hatch for its menu:
  - **Item filter:** allow all, off, whitelist or blacklist.
  - **Loaders:** *Require output inventory* never drops items on the floor; the loader holds the stack until something can take it.
  - **Pushers:** switch between push and pull. A pull beam is purple and stops items just short of the pusher.
- **Pushers are solid.** Crew and cargo can't pass through a stationary pusher block.
- **Pusher beams have no length limit.** A beam passes through walkways, walkway wedges, glass, item nets, ladders and hatches. It drives every item, box and crew member in its path, and stops only at a solid tile (block, wedge, hull, fabricator, loader, another pusher).
- **Loaders are solid blocks**, like pushers: crew, cargo and pusher beams cannot pass through them. A loader sets each stack down on the tile it faces (no throwing). It loads fabricators only with ingredients their recipes use, and turrets only with ammo; anything else it holds until there is somewhere it can go.
- **Loader pickup hotbox.** The area just behind a loader's input face, a little larger than one tile, is its pickup zone. Items resting there, thrown against the loader or falling through it are taken. An empty loader checks every tick, so items in flight are caught; delivery still happens once per cycle.
- **Loaders reach through walkways.** When a walkway, walkway wedge or net is behind a loader, it also takes items lying on that tile or the tile beyond.
- **Safeguards** (`dist/modules/safeguards.js`, limits in `SAFETY`):
  - Speed caps for cargo (40 m/s) and crew (30 m/s).
  - Items wedged inside tiles are moved to the nearest open cell after 2 s.
  - NaN or broken bodies are repaired.
  - Loose stacks merge without loss above 220. Above 320 the oldest are ejected as world loot, never deleted.
  - Ships are limited to 48 pushers and 48 loaders.
  - The server watchdog (`LAG_MS`, default 8 ms per tick) merges and settles idle cargo on any ship that keeps running slow.
- **Rendering.** Zoom snaps to a whole number of screen pixels per tile, and the camera and ship origins snap to device pixels. Tiles therefore never show seams, shimmer or bleeding at any zoom or display scale.

## Art

**Original item icons.** Run `bash scripts/fetch-item-icons.sh` once from a machine with internet access (a Codespace works). It downloads the drednot.io item icons the game uses into `dist/sprites/item-*.png`:
- every ammo type;
- the RC, starter RC, burst and auto turret items and the turret controller;
- the ship shield booster (`repairkit.png`, its name before ℵ10);
- the repair tool.

The game uses them automatically. Any that are missing fall back to the build's own icons (`SPRITE_FILE` in `game.js`). Breaker ammo uses `ammo_slug.png` from your texture pack: slug replaced breaker in ℵ35 and inherited its icon.


The game uses only your art: the sprites from your original build, plus your texture pack (img-2) where the build had nothing. `docs/assets.json` records each file. Taken from img-2:

- flux crystals (`item/res_flux_crystals`)
- the handheld pusher icon (`item/pusher`)
- the placed stationary pusher (`pusher`)
- the blue rammer's saw ring (`bot_saw`)
- the fabricator type badges and item icons (`fab_t_*`, `item_fabricator_*`)
- the loader (`loader`, `loader_base`, `loader_hand`, `loader_arrow`)
- projectile trail and head (`thruster_gradient`, `gradient_circle`)

The handheld pusher icon is the image you sent.

No generated artwork is used.

## Hosting: Render (server) + GitHub Pages (page)
The live game is meant to run hands-off: changes are pushed to `main`, Render rebuilds and restarts the server by itself, and the `gh-pages` branch holds the play page.
- **Server on Render (free plan).** `render.yaml` describes it; `Dockerfile` builds it (Node 22, native Box2D module). One-time setup: on render.com, sign in with GitHub, **New → Blueprint**, choose this repository, **Apply**. After that every push to `main` redeploys automatically. The server lives at `https://notdred.onrender.com` (Render may add a suffix if the name is taken; then update `dist/config.js`).
- **Free plan limits:** 0.1 CPU and 512 MB (a couple of crewed ships play smoothly; more will lag), sleeps after 15 minutes with nobody connected and takes about a minute to wake (the page shows *Waking up the server…* and keeps retrying), and **no disk: saved ships reset whenever the server restarts or redeploys**. Classic mode is limited to 1 player at 10 fps. The developer-menu token is generated by Render (service → Environment → `DEV_TOKEN`).
- **Play page:** `https://gameupstudios.github.io/notdred/` (Settings → Pages → branch `gh-pages`). It connects to the server named in `dist/config.js` unless the link has `?server=`. The server's own address works too.

## Play page on GitHub Pages
The game page (everything in `dist/`) can be served from GitHub Pages at `https://<owner>.github.io/<repo>/`, while the game server runs in a Codespace (or any machine). The `gh-pages` branch holds a copy of `dist/`.
- Share the Pages link with the server in it: `https://<owner>.github.io/<repo>/?server=<codespace>-8080.app.github.dev`. `scripts/codespace-start.sh` prints this exact link and lets the Pages site connect (it adds `https://<owner>.github.io` to `ALLOWED_ORIGINS`).
- Without `?server=`, the page uses the last server you connected to; the address box accepts a host name, an `https://` link or a `wss://…/play` address.
- Classic mode is not available from Pages (it needs the server); use the server's own address for it.
- GitHub Pages only publishes public repositories on a free account.

## Test server on GitHub (Codespaces)

Push this repo to GitHub, a private repo works. Then:

1. Open the repo and choose **Code → Codespaces → Create codespace on main**.
2. The first start builds everything, which takes a few minutes.
3. The terminal then prints a temporary Cloudflare link like `https://random-words.trycloudflare.com` (plus the GitHub Pages link for it, GitHub's own `https://<name>-8080.app.github.dev` address and your dev-menu token). Share the Cloudflare link with testers.

`scripts/codespace-start.sh` opens the Cloudflare quick tunnel automatically: it installs `cloudflared` the first time (`scripts/cloudflared.sh`, into `~/.local/bin`), opens the tunnel, and starts the server set to accept players arriving through it. No account is needed. The address changes every time the script runs; if Cloudflare can't be reached, the script falls back to GitHub's address. `NO_TUNNEL=1 bash scripts/codespace-start.sh` skips the tunnel.

The links live while the codespace runs and stop after GitHub's idle timeout (30 minutes by default; adjustable in your Codespaces settings). If GitHub's address asks testers to sign in to GitHub, set port 8080 to **Public** in the **PORTS** tab. Logs: `/tmp/freeport.log` (server), `/tmp/freeport-tunnel.log` (tunnel).

## Windows: notdred.exe (all in one)

Download **notdred.exe** from the repository's *windows-latest* release (Releases → notdred.exe (Windows, latest)) and double-click it. Nothing else to install: Node, the game, the physics engine and Cloudflare's tunnel are all inside. It starts the server, prints a temporary public link to share (a Cloudflare quick tunnel, reopened if it drops), and opens the game in your browser at `http://localhost:8080`. Saves (ships, ranks, the dev token) are kept in `%LOCALAPPDATA%\notdred\data` across versions; close the window to stop hosting. The file isn't signed, so Windows SmartScreen may warn the first time: **More info → Run anyway**.

**Updates itself (v59):** every time it starts, notdred.exe asks GitHub which build is on the *windows-latest* release. If it's newer, it downloads it, puts it in place of the old .exe (same file name and folder, so shortcuts keep working) and starts it; otherwise it says *Up to date*. Because the repository is private, the first start asks for a GitHub token once: make a fine-grained token at https://github.com/settings/personal-access-tokens/new with *Repository access: Only select repositories → GAMEUPSTUDIOS/notdred* and *Permissions: Contents → Read-only*, and paste it into the window (it's saved only on that PC, in `%LOCALAPPDATA%\notdred\github-token.txt`; a signed-in GitHub CLI or `GH_TOKEN` works too). Press Enter instead to skip updates on that PC (delete `%LOCALAPPDATA%\notdred\no-updates` to be asked again). No internet, or GitHub doesn't answer: it starts the version it has. `NOTDRED_NO_UPDATE=1` turns the check off.

Every push to `main` that changes the game rebuilds it (`.github/workflows/windows-exe.yml`: Visual Studio builds the physics engine from `native/binding.gyp`, `scripts/build-exe.cjs` packs a Node single executable application, and `scripts/exe/smoke.cjs` tests the server, joining a ship and the public link before publishing). Options, as environment variables: `PORT`, `DEV_TOKEN`, `NOTDRED_NO_TUNNEL=1`, `NOTDRED_NO_BROWSER=1`.

## One-line setup on a new machine

On any Linux or macOS machine (Windows: inside WSL), this installs what's missing, downloads the code and starts the server with a temporary public link:

```
curl -fsSL https://raw.githubusercontent.com/GAMEUPSTUDIOS/notdred/main/dist/install.sh | bash
```

**Linux server / VPS that stays up:** add `NOTDRED_SERVICE=1` — it installs notdred as a system service (starts at boot, restarts if it stops, pulls and rebuilds every night at 04:30) and prints the public link and dev token:

```
curl -fsSL https://raw.githubusercontent.com/GAMEUPSTUDIOS/notdred/main/dist/install.sh | NOTDRED_SERVICE=1 bash
```

**No domain at all, fully automatic:** `NOTDRED_DOMAIN=auto` names the server after its public IP (`notdred-96-126-108-134.sslip.io` — sslip.io answers any name ending in an IP written with dashes with that IP; no account, no API key; the older name without `notdred-` keeps working) and sets up everything below for it. At home it also asks your router to forward ports 80 and 443 to the machine (UPnP), renews that every 15 minutes, and follows a changed home IP (new name, new certificate). If the router can't forward (UPnP off, or a provider that shares one public IP among many homes), it says why and a Cloudflare quick tunnel carries players in meanwhile. `cat /run/notdred-net.status` shows the current name, IPs, forwarding and any fallback link.

```
curl -fsSL https://raw.githubusercontent.com/GAMEUPSTUDIOS/notdred/main/dist/install.sh | NOTDRED_DOMAIN=auto bash
```

**Your own domain or No-IP hostname on a VPS (Linode, etc.):** point the hostname at the server's IP, then

```
curl -fsSL https://raw.githubusercontent.com/GAMEUPSTUDIOS/notdred/main/dist/install.sh | NOTDRED_DOMAIN=yourname.ddns.net bash
```

It installs the service (game on 127.0.0.1:8080 only), **Caddy** in front of it with automatic HTTPS from Let's Encrypt (renewed by itself; the game's WebSocket goes through it), a **firewall** that leaves only SSH, 80 and 443 open (and your current SSH port), and 1 GB of swap on small servers. Players use `https://yourname.ddns.net`; classic mode stays on plain `http://yourname.ddns.net/classic` for old browsers. It warns if the hostname doesn't point at the server yet. The server believes forwarded visitor addresses (for the host-token lockout) only from a proxy on the same machine.

(`NOTDRED_SERVICE=1 NOTDRED_LOCAL=1` serves on port 8080 on every interface instead of a Cloudflare link, for your own domain or reverse proxy. `sudo journalctl -u notdred -f` shows the log; `sudo systemctl start notdred-update` updates now.)

On **Windows 10/11**, in PowerShell:

```
irm https://raw.githubusercontent.com/GAMEUPSTUDIOS/notdred/main/dist/install.ps1 | iex
```

It runs the game inside WSL (Windows' built-in Linux): it installs WSL with Ubuntu if needed (then asks you to restart if Windows wants to, open Ubuntu once to pick a Linux username and password, and run the command again), and then does the same setup as below. A GitHub sign-in made on Windows is handed to WSL so you sign in once. The game is also at `http://localhost:8080` on that PC. Options: `$env:NOTDRED_LOCAL='1'` or `$env:DEV_TOKEN='…'` before the command.

The repository is public, so no GitHub sign-in is needed (if it's ever made private again, the script asks you to sign in once, or takes a read-only `GH_TOKEN`). It may ask for your password to install system packages (git, a C++ compiler). Node.js 22 goes into `~/.nvm`, the code into `~/notdred`. Run the same command again to update and restart. `NOTDRED_LOCAL=1` serves on `http://localhost:8080` without a public link; `DEV_TOKEN=…` sets your dev-menu token. The script (`dist/install.sh`, published with the play page) contains no game code.

## Temporary public test link

To host on your own machine with a throwaway public address:

1. Run `npm ci`, then `npm run build:native`.
2. Run `npm run host`.

On Linux and macOS it installs `cloudflared` itself the first time (Windows: `winget install --id Cloudflare.cloudflared` first). It starts the server, then opens a Cloudflare quick tunnel in front of it (reopened automatically if it can't start or drops, printing the new link; the game keeps running at `http://localhost:8080` meanwhile), with the server set to accept players arriving through any `*.trycloudflare.com` link (and from the GitHub Pages site, whose link it also prints), and prints a link like `https://random-words.trycloudflare.com`. Testers open the link and choose **Connect**; the server address fills in automatically.

The link changes every run and stops when you press Ctrl+C. Anyone with the link can play, so share it only with testers. The dev-menu token printed alongside it is for you.

## Run multiplayer

Requires Node.js 22+, npm, and a C++17 compiler (Linux g++, macOS Xcode command-line tools; Windows: WSL).

```sh
npm ci
npm run build:native
npm start
```

Open http://localhost:8080, choose Connect, then Create multiplayer ship. Other clients select the same room. Up to eight players can crew one ship. On macOS, use `CXX=clang++ npm run build:native` if necessary.

The default server listens on loopback only. To accept LAN clients, start with `HOST=0.0.0.0 npm start`, then have them open your host's LAN address and port 8080. Use a TLS reverse proxy and appropriate origin configuration for an Internet deployment. `ALLOWED_ORIGINS` accepts comma-separated exact browser origins. `DEV_TOKEN` optionally enables authenticated test controls. Never put it in client source. `DATA_DIR` changes the default `data/` save folder.

## What this rewrite includes

- Native Box2D 2.4.1 C++ simulation, two physics substeps per 60 Hz tick; server-authoritative actions, inventories, damage and crafting.
- WebSocket crew protocol, independent players, shared ship, single pilot, snapshots and client interpolation.
- Shields absorb attacks. At zero shields the ship is critical; later attacks damage and destroy tiles. Destroyed equipment and its contents become exterior loot. Hull breaches can leak loose cargo.
- Twenty red bots and one green bot in Finch, random respawns, navigation/avoidance and spread attacks. Red bots use standard ammunition and drop explosives; the green bot fires punch ammunition and drops a pusher plus punch ammo.
- Rare, anonymous diamond turret ore; RC turret loot on destruction.
- Hull-mounted three-cell ejectors, corrected portrait proportions/orientation, fixed-pivot directional thruster nozzles.
- Right-click hatch menus with all/off/whitelist/blacklist policies, blocked-output checks and cooldowns.
- Base64/DEFLATE vector saves, validation, checksums, automatic persistence and import/export.
- There are future plans in the works to rewrite the backend fully in C++ to run faster, with better support for the new multithreaded server.  This is going to be vastly superior to using node js worker threads, and will probably make use of shared memory across multiple threads.  

## Scope and outstanding work

This is a hybrid rewrite: the physics solver is C++, while gameplay rules remain modular JavaScript running on Node.js. It is not a full C++ gameplay port. Ships in the same zone share one world through the zone bus (see *Shared zones and PvP*). The hosted static site provides an offline Planck.js preview and a client connection panel; it does not host the native server. Run the downloadable server to use native multiplayer.

Flux crystals and both pushers use the original textures from the second texture pack (img-2). Neither pack has the original per-ammo icons, the ship-shield-booster icon, a projectile sprite or the repair-tool sprite. Only art already in the game is used in their place:
- ammo: the standard-ammo icon;
- shield booster: the build's `booster.png` (the eco-fuel can);
- projectiles: the pack's trail gradients;
- repair tool: `cursor_repair`.

The RC turret item now uses the build's own turret item icon (`turret-placed.png`), not the placed-turret drawing. `docs/assets.json` records the official filenames to replace; these are not claimed to be corrected official assets. The official image host refused downloads in the build environment. Other supplied assets remain their original owners' property; this is an unofficial prototype.

Importing ship saves is a sandbox feature, not a protected multiplayer economy. Sessions use locally stored random reconnect tokens, not accounts. This build has not been load-tested for public production hosting. Snapshots are deltas, and each ship's layout is sent once per change.

## Controls

A/D move, W/S lock onto ladders, Space jump/detach, E interact/helm, R rotate (or switch pusher mode), Q throw toward cursor, click pick up/use/build, right-click dismantle or configure a hatch, B inventory, F2 test menu. Ladders, helm and fabricators remain upright. Shift-click a turret ejects its ammunition. Item stacks cap at 16; leaving drops carried items. Save opens the compressed export/import panel.

## Source layout

- `native/physics.cpp`: N-API interface to native Box2D; persistent worlds and body synchronization.
- `server/native-physics.cjs`: native solver adapter.
- `server/server.cjs`: HTTP/WebSocket transport, rate limits, sessions, room lifecycle and disk saves.
- `server/room.cjs`, `room-runtime.js`: isolated authoritative room and crew action handling.
- `dist/modules/`: construction, cargo, machinery, combat, zones, character movement, hatches and save codec.
- `dist/game.js`: shared state and rendering; `interface.js`: lobby/dev interface; `network.js`: multiplayer client.
- `dist/modules/era.js`: the ℵ30 build definition: zones, portal graph, bot species, drops, recipes and regeneration rules.
- `tests/`: ℵ30 era suite (`era.cjs`), codec tests, and real two-client WebSocket integration tests; `test.cjs`: gameplay regression suite.

Run `npm test` after compiling native physics. `python3 scripts/package_source.py` rebuilds the downloadable source ZIP. Build binaries, installed dependencies and live save data are intentionally excluded.

## Dependencies

Box2D 2.4.1 (MIT), nlohmann/json 3.11.3 (MIT), Node.js N-API headers (Node.js license), Planck.js and fflate (MIT), ws (MIT). Bundled native licenses are in `native/vendor/`; npm dependencies include their licenses. Game image assets are not relicensed by this project.

### Thruster correction
Starter engines now rotate at their corner bearings. Downward thrust uses mirrored outward-facing nozzles, keeping the exhaust outside the cabin without telescoping struts.
