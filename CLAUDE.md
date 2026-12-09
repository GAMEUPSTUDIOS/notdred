# notdred.io — notes for Claude

A drednot.io-style multiplayer ship game (the 2019 build, when flux tech was added). Node server (`server/`), the page
(`dist/`, also served as GitHub Pages), planck physics with a native Box2D module (`build/physics.node`). Read
`README.md` for what exists; `drednot.io/changelog.html` is the reference for how the original behaved.

## Rules from the owner

- **Art:** use only the assets already in the game (`dist/sprites/` and the texture packs the owner supplied). Never
  generate images, sprites or textures, and never draw anything that looks generated or made up. Code is fine.
- **Be careful:** check changes against the tests before calling them done. Fix what you break.
- Keep the desktop page unchanged when working on the phone/tablet controls (`dist/modules/touch.js`), and keep classic
  mode (`/classic`) working back to Internet Explorer 5.

## Working on this server (the Linode)

- The game runs as the `notdred` service from this folder. After changing code:
  `npm run build:native` (only if `native/` changed), then `sudo systemctl restart notdred`.
  Logs: `sudo journalctl -u notdred -n 100 --no-pager`.
- **Every change goes to GitHub.** `notdred-update.timer` runs every night and does `git reset --hard origin/main`:
  anything not pushed is wiped. So for every change: test, `git commit`, `git push origin main`. That also updates
  Render, the GitHub Pages play page and the Windows .exe.
- Player saves are in `data/` (nightly backups in `backups/` next to it). Never delete or rewrite them.
- Restarting drops everyone online for a few seconds: prefer doing it when nobody is connected
  (`sudo journalctl -u notdred -n 50 --no-pager` shows joins and leaves).

## Tests

- `npm test` runs everything (a few minutes; the browser tests skip themselves without Playwright).
- Quick check after a gameplay change: `node test.cjs` and the `tests/v*.cjs` file for that feature.
- Add a test for every bug fixed: it should fail before the fix and pass after.

## Layout

- `dist/game.js` + `dist/modules/*.js`: the game rules, shared by the server (in a VM per ship) and the page.
- `dist/network.js`: the page's multiplayer client. `dist/modules/touch.js`: phone and tablet controls.
- `server/server.cjs`: HTTP + WebSocket server. `server/room-runtime.js`: a ship on the server.
  `server/zone-bus.cjs` / `server/zone-runtime.js`: shared zones. `server/shard-worker.cjs`: ships run on worker threads.
- `native/`: Box2D physics module, and (branch `cpp-core`) the C++ rewrite of the server — don't merge it into `main`
  until every test passes on it.
- `dist/install.sh` / `scripts/net-setup.sh`: the Linux installer (service, Caddy HTTPS, firewall, names).
