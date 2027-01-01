# Public repository boundaries

Everything committed to a branch is visible before CI runs. Inspect staged files and Git metadata locally. Never publish personal data, provider account details, operational settings, unpublished reports, secrets, complete original games, save files, generated cartridges, build archives or copies of private history.

## Approved product source

This public repository holds the full source of both supported games and the platform. That includes:

- The game source with the art, sound, text and maps from the original games that the build needs, and the three small programs it embeds (`game/data/mb_berry_fix.gba`, `mb_colosseum.gba` and `mb_ereader.gba`).
- The browser client, the service source and their tests. Account identifiers, credentials and trainer saves stay out.
- The same kinds of material from the DS games that are being ported: HeartGold and SoulSilver, Diamond, Pearl and Platinum, and Black and White. Issue #224 records the product decision. Every file must be one that a build in this repository uses.
- Material adapted from the HnS fork for HeartGold and SoulSilver, under the same conditions. Credit its authors, and the sources that it credits, in the same change.

Nothing from any other original game may be added without a new product decision on an issue. Original cartridge images, built ROMs and saves never belong here. Tools and settings that reach private storage of original games stay out, and so do details about private sources.

For the DS games, one rule holds for each kind of material:

| Material | Allowed example | Refused example |
| --- | --- | --- |
| Names, numbers and tables | A trainer team that a build compiles | A data dump that no build reads |
| Maps and event logic | A town converted to this engine's map format | The original archive that the map was read from |
| Dialogue and story text | The text of a script on a built map | A script dump for a map that is not built |
| Art, sound and music | A tileset that a built map uses, with its own reviewed line if it is binary | A cartridge image or a whole sound archive |
| HnS source | A script that a built map uses, with its authors credited | A file without its credits, or an HnS addition that no build uses |

Every binary, oversized or otherwise unusual file in an import needs its own line in `game/reviewed-files.txt` or `platform/reviewed-files.txt`, with its path and SHA-256. A directory, a pattern or a file type can never be approved as a whole. A changed file needs a new review.

## Before a push

Stage the files, run `npm run review:files -- game` (or `platform`) if an import changed, and read every line that differs. Then run `npm run check`, which reads exactly what is staged. The list records a review and does not replace one. Check where each new file comes from, its license and required credits.

## Other boundaries

Use an established private reporting channel for sensitive findings. Do not open a public issue with reproduction details that expose users or credentials. A public tracking issue may contain a sanitized description and impact only.

Actions use read-only access by default. The trusted intake workflow can update issues and commit statuses. It must always use default-branch code, never evaluate event text as commands and never run the proposed branch with write credentials. Keep public PRs off personal machines and credentialed runners. Do not introduce production secrets into this repository.

For a suspected disclosure, stop publication and notify the security contact privately. Treat exposed credentials as compromised. Protect affected access before arranging cleanup. Closing a PR does not retract pushed data.
