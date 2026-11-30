# BCM Medical release packaging — 30 November 2026

Build the actual main project at C:/Users/ruanb/Documents/My Games/ArmaReforgerWorkbench/addons/MCB Medical/addon.gproj. Preserve ID MCBMedical, GUID 6AB4B3F3FD215919 and base-game dependency 58D0FB3206B6F859. A staging copy must never replace the normal launcher project.

See [release status](RELEASE-STATUS-20261130.md) for the current artifact and evidence. Older package hashes and acceptance are retained in [packaging history](History/RELEASE-PACKAGING-PRE-20261130.md); none certifies later source.

Current verified local candidate: 100.77 MiB PAK, 635 entries, 102 exact source-matching scripts; external transfer ZIP contains the three runtime files. See release status for exact hashes, paths and remaining gates. Physical mouse interaction passed; keyboard acceptance is partial.

## Published 0.0.12

The [published release record](PUBLISHED-0.0.12-20261130.md) supersedes the old unverified-publisher checkpoint. Actual manifest lists four payload files totalling107,783,862bytes (102.79MiB); all hashes/sizes pass and the PAK matches validation exactly. The manifest selects APL-ND. Source/editable donor files remain local rather than in the public Git file set; compiled runtime files remain versioned.

## Historical local candidate

- Record a SHA-256 source manifest, native tool/game versions and fixture identity before validation. Keep failed attempts separately.
- Direct Workbench packAddon output and its profile outside every publishable addon. Build from the actual main project after native checks.
- Inspect the generated PAK directory. Reject diagnostic addons, QA folders, nested packages, downloaded tools, authoring plugins, logs, screenshots, vendor archives and unintended Blender/FBX source payloads.
- Verify all packed production scripts against source and reject missing runtime scripts. Record entry count, PAK hash and size, and payload hashes for addon.gproj, data.pak and resourceDatabase.rdb.
- Compare size with the previous validated artifact and explain growth. The 3 November baseline was approximately 86.77 MiB; the 20 November package was approximately 97.84 MiB. Compare actual entry deltas instead of treating either as a fixed limit.
- Mount the package with a separate unpublished diagnostic addon and base game only. Verify actual mounts exclude loose production source. Keep source and PAK unchanged throughout acceptance.
- Provide the three files together for local installation. Do not distribute the development directory. A transfer ZIP is not a Workshop publication.

## Publication gate

Before calling the build ready to publish, inspect the actual publisher-generated upload manifest and total upload size against the validated runtime payload. Git ignore rules do not control Workshop packaging. Resolve unexpected files or growth first. Do not modify runtime resources while the user is publishing.

Public backend-authenticated identities, intended mission/addon combinations, Internet/load, controller/console/clean-install acceptance and final asset licence/receipt review require separate evidence. A local PC candidate does not close these gates.
