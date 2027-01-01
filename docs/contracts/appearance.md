# Player appearance

Both targets resolve the stylist selection through CurrentLook in game/src/test_area.c. The source of truth is the existing SaveBlock3.trainerLook (field graphics ID plus one). The reserved SaveBlock2.avatarId stays zero. Neither the save format nor the host layout changes.

| Input | Walking | Other movement | Portrait |
| --- | --- | --- | --- |
| Zero | Target default, respecting alternateTrainerLook | Target movement art for the displayed gender | Target default for that gender |
| Known ID | Selected field model | Target movement art for the selected model’s gender | Selected front or back picture when available |
| Unknown ID | Story gender’s target default | Story gender’s target movement art | Story gender’s target default |

An unsupported state returns the resolved walking model. Movement and rendering never change playerGender or repair the save. The host reports zero for an unknown selection and publishes the resolved catalog entry. The default Kanto walking models use RED_NORMAL and GREEN_NORMAL. The corresponding catalog entries use RED and LEAF.

Emerald distinguishes Mach and Acro bikes. FireRed uses the same bike art for both. Underwater uses surf art in FireRed. Watering in FireRed and the VS Seeker in Emerald reuse field move art. Missing back pictures use the target player picture for the displayed gender. NPC models retain the existing fast-walk substitute for unavailable running frames.

Local battle introductions and the Hall of Fame use the resolved front picture. Gender-specific palettes and scripted poses retain the target assets. Link players, recorded opponents and partners retain their own identities. A recording with only gender and version cannot reconstruct a stylist selection.

Run the Avatar native tests for both targets and the source checks in tests/avatar.test.mjs. Check the number of selected tests on each target.
