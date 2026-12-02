# BCM Medical 0.0.12 — published release record

Published by the project owner on 30 November 2026. The agent did not upload or change the Workshop listing. The local publisher-generated manifest and all listed payload files have now been inspected after publication. This record supersedes the earlier pre-publication access/manifest blockers, not the recorded test limitations.

## Verified publisher payload

- Project MCBMedical, GUID 6AB4B3F3FD215919; title BCM Medical; version 0.0.12; game 1.9.0.42.
- Native bundle timestamp: 30 November 2026, 14:45:41 UTC.
- PAK: 105,666,803 bytes, SHA-256 d57be2007d771dcd824420f056ecae76616fb01b0815f725c2ac381bd49171f8. This exactly matches the validated local PAK: 635 audited entries and 102 source-matching scripts, without diagnostic/tool/source-archive payloads.
- Manifest lists four files: data.pak 105,666,803 bytes; addon.gproj 689; resourceDatabase.rdb 52,744; previewImage.png 2,063,626. Every file's size and SHA-256 matches the manifest.
- Declared publisher file payload: **107,783,862 bytes / 102.79 MiB**. Including manifest.json itself, the preserved directory is 107,789,884 bytes. This is the measured publisher bundle; no unobserved network/transport size is claimed.
- Publisher RDB is smaller than the 84,983-byte local packAddon RDB. Its own manifest hash matches; the PAK and project bytes are identical. The added preview image explains the increase over the three-file local candidate.
- Published description is 4,230 characters and credits Tarpley for the chest seal/BVM and Vamp for FAST IO. Summary is 177 characters.
- **Manifest licence: Arma Public License No Derivatives (APL-ND).** The prepared custom original-BCM licence was not selected for this upload. The source-tree custom notice does not replace the manifest's licence or revoke earlier valid grants. Do not describe this release as uploaded under the custom licence.
- Manifest tags include BCM, TESTDEV and SYSTEMS. Publication is confirmed by the user; the hosted Workshop download was not independently downloaded or re-audited.

## Validation and outstanding review

Accepted evidence remains 36 local native scenarios, 11 loopback dedicated scenarios and eight packed-runtime scenarios. Physical mouse selection/Close passed. Physical H/Escape/gameplay restoration, intended mission/full mod-stack acceptance, public-account/Internet/load/controller/console checks and old-save bag-storage migration retain their recorded limits. Publication does not turn an unperformed check into a pass.

The [asset/receipt review](ASSET-LICENCE-REVIEW-20261130.md) and [third-party notices](../THIRD-PARTY-NOTICES.md) remain applicable. Nine purchases were recovered; some exact source mappings/permissions remain unresolved. The user identified the community providers; no blanket ownership or new third-party grant is inferred.

## Repository and local cleanup

The public Git repository keeps production scripts/configuration, compiled game resources, original text animation sources and documentation. Editable donor files/source maps under Assets are retained locally and excluded from the public Git file set. This avoids adding more raw donor content while the source permissions are unresolved. Existing Git history has not been rewritten; removing files from the current tree does not remove earlier published copies from history.

Temporary isolated dedicated-server and duplicate SteamCMD installations, plus two superseded review patches, were removed after preserving install identity/version/hash records. Published payload, failed and accepted test logs, private receipt evidence, diagnostic fixtures, final source checkpoints, final patch, donor originals and editable sources were retained outside publishable addons. Future native dedicated checks require restoring a matching server; see the external restore note.

## Evidence

Local evidence root: C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130.

- published/0.0.12: preserved actual publisher files and manifest.
- post-publication/publisher-bundle-audit.json: exact file hashes, counts and credit/licence checks.
- post-publication/cleanup-result.json: exact removed paths and reclaimed bytes.
- post-publication/editable-assets-hashes.json: local source preservation checks.
- accepted-local-cases.json, accepted-network-cases.json and packed-20261130-113130/summary.json: scoped accepted tests.

The main Workbench project path and GUID are unchanged. The old three-file candidate ZIP is retained as validation history, not represented as the actual publisher bundle.

Current follow-up: [2 December owner acceptance and presentation review](ACCEPTANCE-AND-PRESENTATION-20261202.md) records successful owner-tested H/Escape, CPR and bag interactions. Earlier automated observations above remain historical. Operation testing is deferred by the owner; current asset evidence is accepted without changing third-party terms.
