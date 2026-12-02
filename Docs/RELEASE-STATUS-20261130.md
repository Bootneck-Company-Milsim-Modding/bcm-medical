# BCM Medical release reconciliation — 30 November 2026

Status: the owner published version 0.0.12 on 30 November 2026. The [published release record](PUBLISHED-0.0.12-20261130.md) verifies the actual publisher manifest and 102.79 MiB payload, including the exact tested PAK. This document retains the pre-publication validation history and unresolved acceptance/provenance limits; publication does not certify those open checks.

## Identity and source

- Production source remains C:/Users/ruanb/Documents/My Games/ArmaReforgerWorkbench/addons/MCB Medical.
- Project MCBMedical, GUID 6AB4B3F3FD215919, display name BCM Medical; base-game dependency only, 58D0FB3206B6F859.
- Installed PC game, Workbench and isolated dedicated server: 1.9.0.42. Archived 1.9.0.37 server results were excluded from current acceptance.
- 285 settings definitions, schema 37: 276 GM editor keys, eight Admin-only lives/suppression keys and one retained hidden legacy tabletAnimationEnabled key. The hidden key does not imply an active tablet animation.
- Existing uncommitted gameplay/assets and archived-tool removals were preserved. Fourteen remaining Blender authoring helper scripts under Source/Equipment were moved, with verified hashes and original relative paths, to external archived-authoring-tools; none was in the PAK. No Git commit, push, Workshop upload or live-server change was made.

## Repairs in this reconciliation

BCMM_CPRAnimation now requests native loiter completion through the character owner's RequestFinishLoitering input API, replacing the removed BroadCastLoiterFinish API. The delayed release retains its exact-command identity guard. No clinical balance or animation data was changed for this repair.

PocketBVM_Packed and HyFin_Packed referenced a missing material/metal.gamemat collider material. Both now use the valid base fabric already used by existing medical props. Both XOBs were rebuilt successfully, passed a focused five-assertion native load/physics check and match their rebuilt source bytes inside the final PAK.

## Evidence and acceptance

All diagnostics, tools, profiles, screenshots, checkpoints, archives and downloaded dependencies remain outside every publishable addon, under:

`C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130`

| Check | Accepted result | External evidence |
| --- | --- | --- |
| Native compile | Script validation successful | compile-native profile/log |
| Owned resources | 534 unique resources; no duplicate GUIDs or stale owned references | final-resource-guid-audit.json |
| Local native scenarios | 36 distinct scenarios passed on actual production mounts | accepted-local-cases.json |
| Clinical matrix | 1,562 assertions, including 472 progressive rhythm/airway/injury-prefix combinations | loose-20261130-093824/DeepClinical |
| Dedicated scenarios | 11 distinct scenarios passed across initial and resumed campaigns | accepted-network-cases.json |
| Packed-runtime smoke | Eight scenarios passed; loose production excluded | packed-20261130-113130/summary.json |
| Archive audit | 635 entries; all 102 production scripts match source; no missing scripts/required resources or forbidden development payloads | package/archive-audit.json |
| Rebuilt models | Both packed XOBs match repaired source | package/rebuilt-model-equivalence.json |
| Frozen payload | All three payload files unchanged through packed and physical checks | package/packed-validation-after.json |
| Transfer archive | Exactly three runtime files; every decompressed entry hash matches payload | package/transfer-integrity.json |

Local scenarios cover baseline/settings, cardiac/clinical safety, assessment, medication/TXA, five fluid variants, native consumable commit, bandaging/surgery, equipment/oxygen, stretchers/living transport, sling retention, sealed bagging/cargo/rollback, lives, controls/UI, CPR motion, fluid boundaries, CCPs and all four limb tourniquet cases. Assertion counts share baseline checks and must not be added as unique coverage.

Dedicated coverage includes CPR owner/peer/late-join animation and release, movement cancellation through the native input pipeline, suppressed-first-request recovery, equipment slots, medical state, four blood/plasma variants, examination qualification and saved-world persistence. The candidate earned medic/AED/fluid privileges; the assistant did not. Qualification survived reconnect, changed loadout and import into a restarted server. Saved-world patient state, finite fluid/oxygen equipment, vehicle cargo and sealed remains were observed by owning, peer and late-join clients. These are backend-disabled loopback diagnostic identities, not public backend-authenticated accounts.

The initial campaign was intentionally paused after three passes; EquipmentSlots was interrupted. A separate remainder campaign passed all eight remaining scenarios with source unchanged. Runtime and diagnostic hashes match across the accepted campaigns. After packed smoke, a gated ownership assignment was added only to the physical UI fixture for its keyboard retry; it changed no assertions or production files.

## Physical input result

Using the actual packed client and OS mouse input, the cursor was visible; clicking Respiratory selected the tab, clicking the chest selected the body region and populated its treatment list, and clicking Close dismissed the menu. These passed with screenshot-backed observations and native menu-transition logs.

Physical H reopening/closing, Escape dismissal and restored gameplay movement remain **unconfirmed**: OS key attempts produced no observed native action/menu transition or movement log in this fixture. A second run with explicit player ownership had the same keyboard result. The panel's initial opening was automatic fixture setup, not proof of H. Physical W cancellation during CPR was not accepted. Native action-pipeline and movement-cancellation tests passed separately; those do not substitute for this remaining physical check. See physical-input-result.json and the two physical-input profiles. Both clients were stopped after evidence capture.

## Local package

Built by native Workbench from the actual main project; no staging project replaced the normal launcher source.

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| addon.gproj | 689 | ac322ec397b8cc347d4ce6e494ec11a5d2bb9bf0daad8a7286b68e0ee614913f |
| data.pak | 105,666,803 | d57be2007d771dcd824420f056ecae76616fb01b0815f725c2ac381bd49171f8 |
| resourceDatabase.rdb | 84,983 | 8485a459d43684d7706107c4c2b9f0d235168a89d7051d14484773179e5141e9 |

PAK size: **100.77 MiB**; three-file payload: 105,752,475 bytes. The 20 November PAK was 102,592,738 bytes; growth is 3,074,065 bytes (2.93 MiB). The inspected delta contains 34 added entries, chiefly HyFin, PocketBVM and retained FAST1 runtime models/textures/presentation resources, and 20 changed entries; no removed entries. No diagnostic addon, nested package, downloaded tool, source FBX/Blender, document, profile or log is in the PAK.

Transfer: BCM-Medical-20261130-PC-candidate.zip, 94,591,134 bytes. SHA-256: 6910ce882d9962c6026c9a875cab87ab5b6620665a7dbebca5203013a72a1e49. It contains only MCBMedical/addon.gproj, MCBMedical/data.pak and MCBMedical/resourceDatabase.rdb. Keep the accompanying source credits and release notes with any review handoff. This archive is a local test candidate, not distribution/licence clearance or a Workshop upload.

## Diagnostic history

The original native compile exposed the removed CPR API. Sandboxed post-repair launches compiled Game but lacked Steam initialization; the accepted native launch had Steam access. Earlier diagnostic failures and interrupted runs remain intact: stale searchable-bag fixtures, missing deterministic cardiac hook, obsolete custom tablet-animation expectation, invalid standing/non-owned CPR setup and the corrected deep-matrix time budget. Fixtures were reconciled with current intended production behavior; clinical rules were not weakened to satisfy them. Wrapper runs that failed or were interrupted retain their original status; only exact successful scenarios enter the accepted summaries.

## Documentation

The [current player acceptance checklist](PLAYER-TEST-02-CHECKLIST-2026-11-04.md), [controls](PLAYER-CONTROLS.md), [CCP/fluid supplement](Training/CCP-AND-FLUIDS.md), [guided training](Training/GUIDED-MEDICAL-TRAINING.md) and [examination guide](Training/MEDICAL-EXAMINATION.md) control current procedures. Completed bagging deletes remaining casualty gear and filled bags have no Search; retrieve gear first. At default fluid timing, whole-blood limb IV takes 100/200 seconds for 500 mL/1 L, versus FAST IO 60/120; pauses and safeguards can change elapsed or delivered volume.

Older Word guides and their detailed Markdown workbook are historical and were not regenerated/rendered. Historical roadmap/queue/packaging notes remain under Docs/History. Source credits and known provenance gaps are retained in [supplied assets](SUPPLIED-MEDICAL-ASSETS.md).

## Remaining publication and deployment gates

- Complete physical H/Escape/menu-to-gameplay input acceptance in an interactive player session; controller and console checks remain separate.
- Test the intended mission/full addon combination, real backend identities, Internet latency/load and a longer player session. This includes authenticated qualification and Limited Lives identity behavior.
- Test migration of old saves containing removed body-bag storage components. New sealed-remains persistence does not establish that migration.
- Resolve asset provenance/receipt gaps and retain required author/source/licence/modification credits. Some source records carry noncommercial or other specific terms; local validation is not redistribution clearance. Final applied-device art/contact and related presentation limits remain as documented.
- Inspect the actual publisher-generated upload manifest and total upload size against this validated runtime payload. **Publisher manifest verified: no.** A local PAK/payload manifest is not that upload manifest. Do not declare Workshop-ready until this gate is closed.

## Subsequent licence and publisher inspection — 30 November 2026

The [asset review](ASSET-LICENCE-REVIEW-20261130.md) now records nine recovered CGTrader purchases, the independently created art handoff, exact attribution and unresolved donor permissions. [The custom BCM licence](../LICENSE.txt) allows gameplay use but requires permission to reuse original BCM code/assets; [third-party terms](../THIRD-PARTY-NOTICES.md) and earlier valid grants are excepted. This source notice does not alter the already audited runtime PAK or prove that Workshop users receive the notices.

Actual publisher inspection encountered a native author/contributor access denial. Only the metadata dialog was opened; its Publish button was not pressed, no publisher bundle/manifest was generated and no upload occurred. The inspection Workbench was closed following the user's question about publishing. Publisher upload size remains unverified; the runtime package size above is unchanged. See external publication-review/publisher-inspection.json. No further publisher UI action is pending.

## Correct-account publisher reinspection — 30 November 2026

Author/contributor access is now confirmed. The [publisher reinspection](PUBLISHER-REINSPECTION-20261130.md) supersedes the earlier access-denied blocker: listing metadata was read successfully, including APL-ND, Test visibility and proposed0.0.12 over0.0.11. Description/attribution fixes were prepared only as external drafts. No metadata was changed, Publish was not pressed, and no bundle/manifest/upload was generated. Actual publisher contents and upload size remain unverified because the next workflow control is Publish and the user explicitly prohibited that action. The main project remains open with its publisher dialog closed.

## Post-publication reconciliation

The actual publisher bundle is now preserved and verified, closing the earlier local manifest/size evidence gap. The manifest lists APL-ND, not the prepared custom licence. Both community providers are credited in the 4,230-character description. See [published record](PUBLISHED-0.0.12-20261130.md) for exact sizes, cleanup and remaining limits.

Current follow-up: [2 December owner acceptance and presentation review](ACCEPTANCE-AND-PRESENTATION-20261202.md) records successful owner-tested H/Escape, CPR and bag interactions. Earlier automated observations above remain historical. Operation testing is deferred by the owner; current asset evidence is accepted without changing third-party terms.
