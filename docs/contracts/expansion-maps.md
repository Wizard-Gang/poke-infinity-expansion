# Expansion map comparisons

Run `node --test tests/expansion-maps.test.mjs` from the repository root with GNU Make and a C++17 compiler named `c++`. The [compatibility contract](expansion.md) applies. The suite runs offline as part of `npm run check`.

## Reference records

- [Emerald Expansion map compiler](https://github.com/Wizard-Gang/pokeemerald-expansion/blob/e5c113b4a26c29443b57dfa0cd3ea850e927d4ae/tools/mapjson/mapjson.cpp#L165-L183) supplies the day and night music fields. Its [warp order](https://github.com/Wizard-Gang/pokeemerald-expansion/blob/e5c113b4a26c29443b57dfa0cd3ea850e927d4ae/tools/mapjson/mapjson.cpp#L309-L315) and [layout selection](https://github.com/Wizard-Gang/pokeemerald-expansion/blob/e5c113b4a26c29443b57dfa0cd3ea850e927d4ae/tools/mapjson/mapjson.cpp#L796-L805) define the common cases.
- [HnS warp records](https://github.com/Wizard-Gang/pokehns-expansion/blob/167aa6d537b109bb229c231ddce4616974c4da71/tools/mapjson/mapjson.cpp#L286-L292) use the same coordinate, elevation, destination index and map order. Its [layout encoding](https://github.com/Wizard-Gang/pokehns-expansion/blob/167aa6d537b109bb229c231ddce4616974c4da71/tools/mapjson/mapjson.cpp#L775-L800) has a distinct hns tag. The product selector uses johto and explicit profile overrides. The test checks the logical selection only. Raw HnS layouts still require conversion review under [#7](https://github.com/Wizard-Gang/poke-infinity-expansion/issues/7).

## Expected output

The fixture runs the target-selection section of the game Makefile with the real map rules and locally compiled mapjson. All generated files, including the compiler's heal-location rewrite, stay in a temporary tree. West, East and North occupy map slots 0, 1 and 2 in one group and layout slots 1, 2 and 3. Excluded slots keep their number and a null pointer.

| Edition | BUILD | Expected maps and layouts | Warp |
| --- | --- | --- | --- |
| Emerald | emerald | West | West to West |
| FireRed | firered | East | East to East |
| LeafGreen | firered | East in the same combined build | East to East |
| HeartGold fixture | heartgold | East and North | North to East, East to East |

The [shared build selector](../../game/Makefile) combines FireRed and LeafGreen. The [region filters](../../game/tools/mapjson/mapjson.cpp) allow Kanto reuse without duplicating data. Both East records opt into HeartGold. The negative cases change a region, remove the layout override, point to a filtered map, drop music or remove a script trigger. The comparison must catch each change even if generation succeeds. A nonexistent layout must fail in the compiler itself.

These cases check emitted symbols and records. They do not assemble a cartridge, run scripts, prove that a tile is walkable or validate real edition selection. Revisit the matrix when profiles, filters or pins change. SoulSilver coverage remains open under [#7](https://github.com/Wizard-Gang/poke-infinity-expansion/issues/7).
