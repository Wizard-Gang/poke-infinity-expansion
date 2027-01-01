# Release package

What a release would deliver, and what the product owner reads before approving it. The code is in `tools/release/`, and `tests/package.test.mjs` checks every rule below with a made-up package.

```sh
npm run build                                   # both games and the site, from one clean commit
npm run package                                 # seals them and prints the folder
npm run package:check -- build/packages/<digest>
npm run package:report -- build/packages/<digest> destination.json
```

These commands publish nothing and need no provider credentials. Run them in [the toolchain container](../toolchain.md) or on any machine that can build and has Google Chrome.

- **Seal.** Copies the built site, bundles the service and measures both. It refuses a site or generated world data that changed after the build of the commit, a missing, extra or repeated game, a shared slot, a wrong save profile, an unknown schema or layout, a changed download and a game that would open in place of another.
- **Check.** Serves the sealed files on a scratch service. A new trainer in each game saves, reloads and resumes, and the other game refuses that save. The package is measured again before and after.
- **Fetch.** Copies a package that was sealed and checked in the container to the Mac, together with the results of its checks. See below.
- **Report.** Compares the package with the live version. It exits with an error while anything blocks an approval.

Never build again after the checks. A changed byte makes another package, which needs its own checks and approval. When a package fails, keep it for the investigation, correct the fault on main and seal a new one. The live version stays as it is. To delete an old package, make it writable first with `chmod -R u+w`.

## From Docker to the Mac

The Mac publishes, so the checked package has to leave the container. Run this on the Mac, in a checkout of the same commit, before the container is removed:

```sh
node tools/release/fetch-package.mjs <container>:/home/node/source/build/packages/<digest>
```

It copies into a temporary folder, measures every file again and checks that the copy is read-only. Only then does the package get its name in `build/packages/`. An interrupted, changed or writable copy is refused and removed. If the command itself was stopped, delete the leftover `build/packages/.fetching-*` folder after `chmod -R u+w`. The package in the container stays as it is. A plain `docker cp` to a folder fails, because the package is read-only.

Deliver this package and never one that was sealed again on the Mac. A Mac build and a Docker build of one commit give two package digests, because the two games are compressed differently. The checks and the approval belong to one digest.

## Fields

Every digest is SHA-256 in lowercase hex. Every size is in bytes. `format` rises when a field changes its meaning.

A sealed package is a read-only folder in the ignored `build/packages/`. It holds `package.json`, `site/` and `service/`. The check results and the report lie next to the folder, so they never change its bytes. All of it stays on the machine.

### `package.json`: what would be delivered

| Field | Value |
| --- | --- |
| `format` | `1` |
| `commit` | The one commit that both games, the site and the service come from |
| `digest` | The package digest. It covers every file of `site/` and `service/` and the service settings. This is the identity that an approval names. |
| `site` | `{ sha256, contentSha256, files }`. `files` maps each name to `{ bytes, sha256 }`. A compressed file also has `content`, the size and digest of what is inside. |
| `service` | `{ sha256, files, settings }`. `files` as above. `settings` has the compatibility date and flags, bindings, migrations and asset routing. It has no name, address or account. |
| `games[]` | `{ id, target, main, title, rom, file, manifest, catalogSha256, saveId, saveSchema, saveLayoutSha256 }`. `rom` is `{ bytes, sha256 }`. `file` and `manifest` are names in `site.files`. Exactly one game has `main: true`. `catalogSha256` is `null` for a game without a catalog. |

`_headers` and `_redirects` are in `site.files`, but the provider takes them with the settings of a version. So `service.sha256` covers them, and no plan lists them as a file. `packageDigest()` and `verifyPackage()` in `tools/release/package.mjs` hold the digest rule for every reader.

The service is bundled once, when the package is sealed. The publisher must send that file as it is, without bundling it again.

### `destination.json`: what is live now

Input for the report, observed at the destination. The publisher observes it again just before it writes. The report treats anything that is absent as unknown, never as unchanged.

| Field | Value |
| --- | --- |
| `format` | `1` |
| `address` | The site address |
| `version` | The provider's name for the active version. Restricted: keep it off GitHub. |
| `commit`, `digest` | From the live site and from the record of the last verified attempt. `digest` is `null` when the live version was not sealed this way. |
| `build` | The live `build.json` |
| `site` | `{ files }`, in the same shape as above |
| `service` | `{ sha256 }`, or `null` when unknown |
| `confirmed[]` | Names from `site.files` whose bytes this publisher stored at the destination. Only these can be reused. Empty for a version without a verified record. |
| `usage` | `{ <allowance>: { used, limit } }`. `limit` is optional and replaces the free one. |

### `report.json`: what the owner reads before approving

| Field | Value |
| --- | --- |
| `format`, `commit`, `digest` | As in `package.json` |
| `createdAt` | Time in UTC |
| `destination` | `{ address, version, commit, digest }`, or `null` when no destination was given |
| `rollback` | `{ version, commit, digest }` of the version that is live now, or `null` |
| `checks[]` | `{ name, passed, total }`, run on these exact bytes |
| `omissions[]` | `{ name, reason }` |
| `saves[]` | `{ id, from, to, effect }`. `from` and `to` are slots. `effect` is `new`, `fresh` (every trainer starts again), `compatible` or `current`. |
| `plan` | `{ upload[], reuse[], remove[], service, bytes, sha256 }`. The lists hold file names. `service` is `upload` or `reuse`. It is `reuse` only when nothing at all changes, because the provider keeps the service and the list of files in one version. `bytes` is the size of everything to send. `sha256` covers the destination, the package digest and the lists, so an approval can name one exact plan. |
| `games` | `{ changed[], reused[] }`, by game ID |
| `usage[]` | `{ name, needed, used, limit, state }`. `state` is `ok`, `unknown` or `over`. |
| `problems[]` | Reasons why this package can't be approved |
| `warnings[]` | What the owner must know first, such as a fresh start or an unknown usage |
| `ready` | `true` only without problems. It is no approval. |

An identical package gives empty `upload` and `remove` lists, `service: "reuse"` and `bytes: 0`.
