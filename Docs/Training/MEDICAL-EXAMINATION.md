# BCM Medical Examination

In Game Master, search for **BCM Medical Examination Board** and place it on level ground with room for a casualty to spawn three metres in front. Set out treatment supplies, including dressings, splints, airway and chest equipment, blood, a BVM and an AED. The final cases need advanced equipment. If your server restricts it to medics, a qualified assistant can operate it during the exam.

Choose **Start medical examination** on the board. Every attempt runs the same five cases in order, from a single bleeding wound to cardiac arrest with multiple injuries. Each casualty has five minutes. The board advances after a save, a death or a timeout. A save requires the casualty to be awake, standing and stable for three seconds. Four saves earn a pass.

Other players can assist. Only the player who starts the exam receives the score and the qualification. That player can end the attempt at the board.

## Server records

The first pass creates `BCMMedicalExaminationsPassed.json` under the server's `$profile:`. On the Windows dedicated test server this resolved to the `profile` subfolder inside the directory supplied with `-profile`. The file records each successful attempt with the player name, Reforger ID, UTC date and time, number of cases, number saved and score.

The server grants the BCM medic role on passing, then restores it when the same Reforger identity reconnects or spawns in another loadout. BCM features configured as medic-only use that role. GM can still assign the manual medic role independently.

To transfer qualifications, stop the destination server and copy the JSON into its corresponding profile location. If the destination already has passes, merge the two `passes` arrays before restarting to retain both sets of records. Both servers need the version of BCM Medical that includes the examination.
