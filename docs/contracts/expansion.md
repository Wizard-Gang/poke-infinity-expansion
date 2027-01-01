# Expansion compatibility

Every current and future game must preserve applicable expansion formats, tooling and observable behavior. Apply the same rule to shared engine, editor, build, browser and save changes. Use one implementation with regional data and configuration. A separate code path needs a reviewed reason and a regression test.

## Choose the comparison

- Use [Emerald Expansion at e5c113b](https://github.com/Wizard-Gang/pokeemerald-expansion/tree/e5c113b4a26c29443b57dfa0cd3ea850e927d4ae) for common engine conventions, maps, scripts and builds. The [product source](../../game/README.md) records the adopted base. Compare later upstream changes separately.
- Use [HnS at 167aa6d](https://github.com/Wizard-Gang/pokehns-expansion/tree/167aa6d537b109bb229c231ddce4616974c4da71) for Johto and Kanto progression. For edition-specific behavior, cite the approved edition requirement and identify any conflict with HnS. Use an approved edition source for mechanics absent from both references.
- [Daily sync](../reference-sync.md) moves the forks. Changing a comparison revision needs a reviewed diff and a replay of affected cases. Keep CI reproducible with local fixtures. Apply [source and credit checks](../../SECURITY.md) before any import.

## Evidence for each change

Record one row per affected edition and scenario in the issue or linked test report. Include the product commit, reference commit or approved requirement, build options, starting state, inputs, expected and observed outcomes, check command or replay steps, and result. Link the rows from PR Evidence and report executed and expected counts. Shared changes cover every affected profile, even when two editions share one cartridge.

| Boundary | Positive check | Boundary check |
| --- | --- | --- |
| Editing and build | Compile a minimal map, layout and event script with the applicable tools. Compare IDs, fields, warps and target selection. | Reject a dangling reference and verify an excluded region stays out. |
| Gameplay | Replay identical inputs from a known state. Compare movement, interactions, battles, encounters, time and progression as affected. | Exercise the opposite side of a gate, such as a locked route or weekday rollover. |
| Host and saves | Repeat the affected scenario in the browser and reload a disposable slot. Compare visible state with the engine and verify [target registration](README.md#supported-games). | Refuse foreign saves without modification and check [slot isolation](saves.md). |

Mark a row **match** only when the recorded observations agree. An **exception** needs a linked decision, rationale, affected scope, expected difference, regression test and condition for revisiting it. Obtain a product decision for player-visible changes. Keep missing, skipped, zero-match and unexplained results **open** with a linked issue. They cannot establish compatibility or complete the affected feature. Reviewers verify the evidence before approval.

For example, the combined FireRed and LeafGreen build must demonstrate both selections even though upstream builds them separately. A missing SoulSilver run leaves that edition open. HnS progression-based events cannot prove weekday behavior. Test the scheduled event before and after rollover against the approved clock requirement and document the difference.
