# Asset licence and receipt review — 30 November 2026

**Outcome: reviewed, with unresolved publication blockers. Not blanket licence clearance.** The custom [BCM use/reuse licence](../LICENSE.txt) now implements the user's choice: using the mod is allowed; reuse of original BCM code/assets requires permission. It excludes third-party works, sample-derived portions and prior valid licence grants. [Third-party notices](../THIRD-PARTY-NOTICES.md) preserve separate credits and conditions.

## Evidence examined

- Current 635-entry runtime PAK and source import mappings (28 historical MedicalAssets selections), current supplied-asset/source briefs and Bohemia sample notice.
- Downloads/Mod Assets and its nested ZIP notices; Mod Assets.zip; FAST IO and Guedel Tube exports; the 17 November handoff ZIP including nested four art packs and reference notices.
- Connected Gmail purchase-confirmation searches: a 27 October CGTrader receipt with nine paid items, plus a June glow-stick purchase outside the current medical-donor mapping. Private receipt evidence is external, not in the addon or publication text. Purchase emails do not state the purchase-time licence selection.
- Current primary product pages and [CGTrader terms, sections 20–23](https://www.cgtrader.com/pages/terms-and-conditions), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/legalcode.en), [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/legalcode.en) and [Bohemia APL](https://www.bohemia.net/en/licenses/arma-public-license).

Review evidence: C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130/publication-review. No private email address, order/download token or purchase amount is required in public attribution.

## Confirmed progress

1. The nine-item CGTrader receipt is recovered. AED pads, inventory splint, BVM, SurgeryKit, SutureKit and suction have source-name matches; Cannula is a likely mapping requiring exact supplied-file confirmation. The later paid blood-bag donor is distinct from the older source used by the historical runtime import. The injection-instrument set is recorded separately.
2. Current product pages show Royalty Free for AED, splint, Cannula, SurgeryKit, SutureKit and the later blood bag, and Royalty Free (no AI) for Ambu bag and VAC. These observations are not a reconstruction of purchase-time terms. Incorporated game use under the current terms depends on a protected/proprietary compiled format and preventing stand-alone redistribution; raw FBX/Blender/vendor textures must not be shipped. The audited PAK has no source FBX/Blender/vendor archive files. A Workshop mod-specific written grant remains the clearest resolution if the seller's licence/order terms differ or the use is uncertain.
3. The nested art handoff identifies FAST1/retained FAST1, PocketBVM and HyFin as independently created Blender game art, with original label artwork and Bohemia reference geometry separately identified. This corrects the earlier export-only assumption that no provenance text was present for those four packs. No purchase receipt is inferred for independently created art. Creator/ownership records should be retained with those sources.
4. Exact CC metadata supports the main AED, GenericInjector/coloured variants and oxygen mask. These source records are retained with author, material/source link, licence link and modification notices. Reuse restrictions in the custom BCM licence cannot override their original rights.
5. Bohemia sample-derived portions remain APL: attribution, noncommercial and Arma-only. The original BCM code is not made APL merely by referencing base-game resources; sample-derived material is separately excepted.

## Open items that prevent blanket clearance

| Selection / source | What is missing or constrained | Required resolution |
| --- | --- | --- |
| Better Epinephrine + Better Injector / SurvivalKit_AutoInjectorV1/V2 | No matching receipt or author/licence grant recovered | Identify vendor/product and licence, or confirm original authorship with source record |
| Better Morphine / SM_MorphineShot | No matching grant; separate doodyk2019 CC morphine is an alternate | Exact original product/permission |
| Better Pulse Oximiter / Pulse+Oximeter.fbx | Selected 4,124-triangle model is not the separately attributed CC alternate | Exact original product/permission |
| Earlier blood+_bag.fbx and fluid-derived assets | Later iQeno receipt covers blood+bag.fbx, not automatically this earlier file | Trace actual mesh/material origin and rights |
| Stretcher/Stretcher.fbx; Monitor/Monitor(1).fbx; Laryngoscope.fbx; Chest Seal/Dressing.blend | Supplied files present; no exact receipt/licence recovered | Original source/product/author grant |
| VascularAccess + applied Cannula | Cannula receipt recovered, but imported TS_MDL source identity not conclusively tied to that product | Match purchased download to imported file, retain applicable licence |
| Body-bag/corpse donor and derived folded bag | Existing converted sources, no original author/purchase grant recovered | Owner/source permission record; do not infer ownership from folder name |
| Guedel_Final.fbx | Export and textures only; no author/source licence in its folder | Confirm who created it and what donor/reference material was used |
| Oxygen mask + APL sample-derived material | Noncommercial constraints | Ensure release/use model satisfies those licences or obtain separate permission/replace material; a free Workshop download alone does not establish this |
| Injection-instrument donor / Chest Drain/01.rar | Receipt exists, current product is Editorial (no AI), unsuitable to assume ordinary game-asset rights | Keep donor unapproved. Establish whether any derivative is shipped; obtain purchase-time game-use grant or replace if used. No direct runtime import mapping was found; BCMM_ChestDrain's provenance is not proven by its generic name |
| Staged maxmesulius oral airway | Embedded CC Attribution-ShareAlike, exact version not supplied | Resolve version and derivative mapping if used; it is not evidence for the separate Guedel export |

Current product page: [Parts of medical injection instruments](https://www.cgtrader.com/3d-models/science/medical/parts-of-medical-injection-instruments). The source map does not identify this donor among the 28 imported MedicalAssets entries; this is evidence of no identified mapping, not proof of absence from every subsequent derivative.

## Attribution and custom-licence placement

The root licence and third-party notices are complete source-side notices for the evidence recovered, with gaps explicitly labelled. They are not a transfer of rights from unresolved donors. Current PAK filters exclude Markdown/TXT; publish the licence terms and attribution through the actual Workshop metadata and accompanying documentation. Do not label the entire mixed bundle MIT, wholly BCM-owned or wholly proprietary. Check whether previous releases granted APL or other rights before changing the listing: the new licence does not revoke an earlier valid grant.

No source model was replaced, no clinical/runtime code changed, and no new right was invented to close a missing receipt.

## Actual publisher manifest and upload size

An isolated Workbench instance opened the actual main project, keeping its GUID unchanged. Offline mode disabled the publishing menu; normal backend mode opened the metadata dialog but returned: “You must be the project's author or contributor to access the publishing.” The dialog's Publish button was not pressed. The instance was closed after the user asked why the publishing interface was open.

No existing publisher bundle was found at the stored MCBMedical working directory. No manifest was generated and no upload occurred. Consequently actual upload size is **unverified**. The earlier local runtime payload remains 105,752,475 bytes, including the 105,666,803-byte PAK; these are not presented as the publisher upload size.

[Bohemia's publishing documentation](https://community.bohemia.net/wiki/Arma_Reforger%3APackaging_Process) describes a bundling phase and a later upload-size confirmation. Completing the check requires access by the actual author/contributor and a locally generated bundle, stopping before upload confirmation. Do not change the GUID, impersonate another author or submit an upload to bypass access denial. Further publisher UI work is left for clarification with the user.

### Later correct-account check

The user switched accounts and author/contributor access now works. See [publisher reinspection](PUBLISHER-REINSPECTION-20261130.md). The earlier denial above is historical. Actual bundle/manifest/size still remain unchecked: no Publish action was taken, and no listing licence was changed. Current saved licence is APL-ND; Custom is available and root LICENSE.txt is present. Existing donor-rights findings are unchanged.

### Community provider attribution

The project owner confirmed on 30 November 2026 that Tarpley provided the chest seal and BVM assets, and Vamp provided the FAST IO assets. The description draft gives both special recognition, and THIRD-PARTY-NOTICES.md records their contributions. This resolves the named-provider attribution for those items; it does not by itself establish an underlying licence grant or change the other donor findings.
