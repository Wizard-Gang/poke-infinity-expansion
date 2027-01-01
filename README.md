# pokeinfinity

> Migration in progress. Keep dispatch, release preparation and publication paused until the new workflow IDs and release records are verified.

One public repository for engineering decisions, independent review and release tracking. The first change establishes the workflow. The product migration has its own acceptance checks and has not started.

## Start here

- Agents start with the [walkthrough #3](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/3), hand off on the [message board #2](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/2) and choose work from the [goal board #4](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/4).
- [Open a tracked issue](https://github.com/Wizard-Gang/pokeinfinity-expansion/issues/new/choose) before making changes.
- Read [Contributing](CONTRIBUTING.md) and [the review process](docs/governance.md).
- See [release preparation](docs/releases.md) for the evidence needed to ship.
- Follow [security and publication boundaries](SECURITY.md). This repository is public.

## Repository map

| Directory | Responsibility |
| --- | --- |
| [game/](game/README.md) | Reviewed engine, game source and assets |
| [platform/](platform/README.md) | Browser and service integration boundary |
| [docs/contracts/](docs/contracts/README.md) | Shared interfaces and compatibility decisions |
| [.github/](.github/) | Issue intake, PR template, Actions and expected repository rules |
| [tools/governance/](tools/governance/) | Validation shared by development and release preparation |
| [tests/](tests/) | Positive and negative checks for the controls |

## Local checks

Use Node.js 22 or later and npm. The governance tools have no external package dependencies. Run `npm run check` from a checkout. Run `npm run build` to build both games and the site from a clean commit, as [the platform guide](platform/README.md#build) describes. Run `npm run audit:github` separately to compare the live public rules with the expected configuration. No game, service or provider credentials are needed for the source checks.

[The publication boundaries](SECURITY.md#approved-product-source) say which game content belongs here. This repository does not run a production deployment yet.
