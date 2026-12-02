# Oxygen-mask refinement and update handoff — 2 December 2026

The ordinary oxygen mask is separate from the PocketBVM. Its cup has been replaced with an original contoured, thin-walled mesh and neutral clear material. The open rim now faces the character; the dome points outwards. The original donor reservoir remains, with its attribution and CC BY-NC terms preserved. The original source and rejected prototypes are preserved externally; only the accepted compiled mesh/material are versioned publicly.

The accepted default remains maskOffsetForward 0.15 m. The new rim is recessed within the model by 0.025 m, with 0.034 m of dome depth, providing nose clearance while bringing the rim toward the face. Existing saved GM offsets are not overwritten. Unusual faces, custom uniforms and extreme configured offsets can still need adjustment.

## Presentation evidence

External root: C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130.

- loose-20261202-161115/PresentationReview: fourteen captures and cosmetic-isolation assertions passed. Front/side views on US unarmed and rifleman faces and the supine unarmed view were visually inspected. The rifleman lying face view remains inconclusive because that fixture settled face down.
- loose-20261202-161237/summary.json: real BVM ventilation seven checks, applied visuals 700, release assets five and hidden body-bag slot twelve all passed on the final loose source.
- packed-20261202-161351/summary.json: BVM seven, presentation fourteen, applied visuals 700, hidden bag twelve and release assets five checks passed using the packed production addon only. Diagnostic code remained external.
- cosmetic-20261202/final-resource-audit.json: 535 unique owned resources, no duplicate GUIDs or stale owned references.

Native tests establish the stated functionality and resource isolation; screenshots establish the reviewed fit. They do not certify all faces or third-party gear. Chest props can still overlap binoculars, chest rigs or weapons on some loadouts. No broad gear placement rewrite was included in this visual fix.

## Prepared package

Built from the actual main MCB Medical project, identity MCBMedical / 6AB4B3F3FD215919, with base-game dependency only. The bundle remains external:

main-package-20261202-161255/packed

The runtime PAK is 105,616,358 bytes (100.72 MiB), SHA-256 3494b9014d5d5ec47b8482483e36cc02872fc51a2e2d1d12e82bc1d49502c599. It contains 636 entries and all 102 production scripts match current source. It is 50,445 bytes smaller than the preserved 0.0.12 upload. The added entry is the clear oxygen-cup material; other deltas are the mask, BVM placement, body-bag slot/visibility and mask default. No QA, nested addon, tool, source model or development archive is included.

This is a local package, not a Workshop upload. The old 0.0.12 publisher manifest is historical and must not be presented as the manifest for this candidate. Keep the same project identity when publishing. The native publisher must generate its own manifest, and its data.pak must match the hash above before that generated bundle is treated as this validated candidate. Actual publisher payload size includes its database/preview; it is distinct from PAK size.

Operation-scale qualification/lives, reconnect, full mod stack, long sessions, old-save migration and controller/console checks remain deferred/unverified as recorded in the roadmap. No Workshop submission was made by the agent.

Publisher inspection: the correct main project fetched previous version 0.0.12 and proposed 0.0.13. The existing APL-ND selection, SYSTEMS category, BCM tag and Test visibility were left unchanged. The local form was filled with the prepared 4,301-character description (including Tarpley/Vamp recognition), 177-character summary and current change notes. Publish was not clicked. A fresh native upload manifest has therefore not been generated or verified; the preserved 0.0.12 manifest remains historical.

The optional transfer ZIP contains only addon.gproj, data.pak and resourceDatabase.rdb; it is stored outside the addon in main-package-20261202-161255. Eight critical packed resources, including the deployed BVM mesh/animation and the oxygen-mask material/model, match current source bytes.
