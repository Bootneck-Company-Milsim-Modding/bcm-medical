# BCM Medical

BCM Medical is a standalone Arma Reforger medical and casualty-recovery addon. Its production project depends on the base game only. This public repository contains the current code, compiled runtime resources and player documentation. Editable donor models and source texture maps under Assets remain local and are excluded from public Git; existing history is unchanged. Development tools, automated fixtures and validation evidence are kept outside the publishable addon.

## Published checkpoint — 0.0.12, 30 November 2026

The project owner published 0.0.12. The [published release record](Docs/PUBLISHED-0.0.12-20261130.md) verifies the actual publisher manifest, 102.79 MiB file payload and exact match to the tested PAK. The manifest uses APL-ND; the prepared custom licence was not selected. Earlier candidate/access summaries below retain their historical test limits.

## Validation checkpoint 30 November 2026

The current release reconciliation is recorded in [release status](Docs/RELEASE-STATUS-20261130.md). It supersedes older readiness claims and package hashes. CPR completion now uses the engine's owner-ordered loiter input API for Reforger 1.9.0.42. See the [current player acceptance checklist](Docs/PLAYER-TEST-02-CHECKLIST-2026-11-04.md) for the remaining physical input and server checks.

The GM-placeable [Medical Examination Board](Docs/Training/MEDICAL-EXAMINATION.md) runs five cases, requires four saves and records successful candidates on the server. Qualifications restore the BCM medic role on reconnect and loadout changes. The latest equipment includes FAST IO and the Guedel airway; inventory slot silhouettes follow the sling and folded-stretcher meshes.

The current native arsenal checks enumerate 34 medical entries, including native supplies. There are 285 saved settings, with settings schema 37. Lives and suppression are available through BCM Admin in the left pause menu for full Game Masters; the panel also provides medic-access restrictions. Remaining scenario properties use fourteen BCM Medical headings. Autonomous medical AI has been removed; players can still treat NPC casualties.

Deployed stretchers establish a configurable CCP with native healing support, faster treatment for everyone, reduced bleeding and slower survival clocks. A medic can switch its small under-stretcher marker between blue and red. Blood, plasma and BCM saline attach to the patient after a short application and continue infusing while other care proceeds. See the [current CCP and fluid training update](Docs/Training/CCP-AND-FLUIDS.md).

Suturing defaults to 30 seconds per wound. The advanced menu offers single-wound suturing and Suture all wounds for the selected body region; the batch reserves only eligible wounds and sums their treatment time. Tourniquets can be applied to bleeding limbs from the circulation menu using the actor's native tourniquet supply. New/default settings allow non-medics to perform treatments; saved server restrictions are preserved.

Whole blood and AB plasma each have 500 mL and 1 L variants with transparent PVC pouches and printed capacity labels. One litre takes twice the 500 mL infusion time at the same flow rate, and partial contents remain finite. Saline retains its native model and existing BCM fluid behaviour. Native procedure animations hide bulky BCM treatment props while retaining inventory requirements; injection needles remain visible.

Current external release tooling and evidence: `C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130`. Older asset-building Workbench plugins and evidence are indexed in QA-ARCHIVE-LOCATION.txt; they are excluded from the production package. See [validation](VALIDATION.md) for the tested scope and remaining player checks. Older linked player documents below retain their original setting counts.

Implemented systems include external and internal bleeding, dressing wear and closure, projectile extraction, leg fractures and facility repair, airway and side-specific chest treatment, oxygenation and circulation, CPR and AED workflows, pain and six medications, typed finite fluids, independent drips, finite oxygen and retained monitoring devices. Optional redistributed-fluid burden and stable-care blood-component recovery are disabled by default.

Living carry and crouch-drag preserve the actual casualty and injuries. Conscious players explicitly accept through the medical menu; unconscious patients can be picked up directly. Default unconscious retention requires the inventory-only sling and protects the exact supported held long gun, ammunition and attachments. The current carry pose still needs final human visual acceptance.

Bagging permanently deletes the casualty's remaining equipment and inventory. Named body bags cannot be searched; they support manual/rope dragging, fixed vehicle cargo, burial and sending home. Limited Lives is the deployment allowance system. Suppression, additional focus, applied-device presentation, configurable medic roles and supported native persistence are included.

Two-player stretcher carrying remains shelved and disabled. The GM stationary treatment stretcher is a separate implemented facility/support object. Filled body bags are dragged rather than carried. No ACE code, animation data or addon dependency is imported.

## Player documents

- [Current player acceptance checklist](Docs/PLAYER-TEST-02-CHECKLIST-2026-11-04.md): matching-build setup, controls, treatment, CCP, transport, sealed remains, medic qualification and longer-session checks.
- [Historical medical training guide](Docs/Training/BCM%20Medical%20Player%20Training%20Guide.docx): 30 October treatment workflows, equipment, recovery, instructor drills and settings reference; use the current training supplements for changed behaviour.
- [Historical player test workbook](Docs/Training/BCM%20Medical%20Player%20Test%20Checklist.docx): 101 checks and the older 279-setting worksheet. It has not been regenerated for the current release.
- [Historical checklist source and worksheet](Docs/Training/BCM%20Medical%20Player%20Test%20Checklist.md): older repository-readable workbook with exact setting keys.
- [Current source snapshot and validation limits](Docs/SOURCE-SNAPSHOT-20261031.md).
- [Private test candidate](Docs/PLAYER-TEST-CANDIDATE-20261030.md): package identifier and the previous automated acceptance evidence.

Older development notes preserve their original checkpoints. Their earlier counts, AI plans, incomplete-status statements and animation restrictions can be superseded by the current documents. The previous README is preserved in Docs/History.

## Development and validation

Open addon.gproj in Arma Reforger Workbench. The project identity remains MCBMedical with GUID 6AB4B3F3FD215919; its displayed title is BCM Medical. The base-game dependency is 58D0FB3206B6F859.

Development tools and fixtures are external, at the locations listed in QA-ARCHIVE-LOCATION.txt. Their Tools/SettingsCatalog.json is the settings catalogue; Scripts/Game/BCM_Medical/BCMM_SettingsGenerated.c is the production definition. Use the matching archived Generate-Settings.ps1, Test-ResourceGuids.ps1 and Validate scripts, with all output directed outside every publishable addon. Native validation requires matching installed game/tools and available Steam platform services. The unpublished diagnostic addon is never a production dependency.

Older Word guides and worksheets retain their dated rules and setting counts. The current acceptance checklist, CCP/fluid update and examination guide take precedence. Regenerating Word artifacts requires the external builder plus a separate rendered page review.

The source checkpoint retains the prior 51-stage acceptance, twelve packed smoke phases and packed dedicated-server/three-client transport result. Human Internet/account, input, platform, load, visual and boundary acceptance remain separate. The new human workbook is deliberately unpassed. The 31 October native recheck did not finish because Steam platform initialisation was unavailable; it is not recorded as a new validation pass.

## Source and package boundaries

Assets, Prefabs, Configs, Language, Scripts, UI, Sounds and addon.gproj are runtime/source resources. Source retains editable Blender projects and intentionally named revisions. Tests, Tools, automatic recovery copies, local profiles, generated packages and logs belong outside the publishable addon. Do not recreate .checks here. Cloning this source repository is not a Workshop release/install.

See [supplied asset provenance](Docs/SUPPLIED-MEDICAL-ASSETS.md), [pose provenance](Docs/CASUALTY-POSE-REFERENCE-20261030.md), [release packaging](Docs/RELEASE-PACKAGING.md) and [roadmap](Docs/ROADMAP.md). Final cylinder/tablet artwork, applied-device polish and outstanding donor licence/receipt review are not made complete by committing this snapshot.

## Licence and attribution

The Workshop 0.0.12 manifest selects APL-ND. The [prepared BCM use/reuse licence](LICENSE.txt) is for original BCM contributions where applicable and was not selected for that upload; previous valid grants and third-party terms remain in force. [Third-party notices](THIRD-PARTY-NOTICES.md) and [asset/publication review](Docs/ASSET-LICENCE-REVIEW-20261130.md) preserve separate terms and unresolved donor rights. This does not relicense third-party material or revoke previous valid grants.
