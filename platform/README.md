# Platform

The browser client, Worker and shared-world service that serve the games. Requires Node 22 or later.

`wrangler.jsonc` is for local runs only and names no live service, so a plain `wrangler deploy` cannot reach the site. `live.json` holds the live name, address and route. Keep its name unchanged, because account storage belongs to it. The platform cannot publish. Use the [release procedure](../docs/publishing.md) for an authorized release.

## Build

The games are built from `game/` at the checked out commit, on this machine. No other repository is read. Commit a change in `game/` before staging it. The compiler is described in [the toolchain guide](../docs/toolchain.md).

From the repository root:

```sh
npm --prefix platform ci
npm run build
```

`npm run build` needs a clean commit. It builds every supported game, stages them, packages `platform/dist` and writes the sizes, digests, build inputs and site files to `build/release-inputs/<commit>.json`. That record stays on the machine. It gives the site two digests. `site.sha256` covers the exact files. `site.contentSha256` reads the compressed games by what is inside, because gzip output differs between systems and Node builds. Compare two machines with `site.contentSha256`. `npm run stage` only builds and stages, for the local commands in `platform/`. It takes Emerald alone unless `ROM_PROFILE` names more profiles.

`test/fixtures/host-v1/builds.json` pins the exact build of each game. A manifest and a catalog name the commit they were built from, so their digests are compared with the recorded commit put back in its one place. Every other byte must match. If a game changed on purpose, commit it and run `npm run pin -- <new names>` in `platform/`.

Builds are kept in `platform/.runs/`, by commit, target, mode, compiler and flags. One that no longer matches its record is refused. To start cold, delete `platform/.runs/game`, `platform/.runs/handoffs` and `platform/.runs/assets`.

## Test trainers

No save file is tracked. A check that needs a trainer makes four of them from this commit's Emerald, in Chrome, and keeps them in `platform/.runs/trainers/`. `npm run trainers` makes them on its own. Another ROM, save layout or trainer script makes new ones.

| Trainer | Name | Stands |
| --- | --- | --- |
| 1, 2 | AgentG, AgentH | On the Battle Plaza court, checked in with six rentals |
| 3, 4 | AgentG, AgentH | In the Battle Plaza lobby, with a level 50 Treecko |

`npm run trainers -- --check` also loads, saves and reloads each one, and gives it to FireRed / LeafGreen, which must refuse it. That check builds both games.
