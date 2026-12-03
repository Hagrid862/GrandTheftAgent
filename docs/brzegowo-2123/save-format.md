# Ewa's checkpoint

Finishing the conversation with Maja, finding the children and installing the stop sign each save one checkpoint. A returning player resumes at a safe location for that step. Maja remembers whether she spoke on the microphone. After the last checkpoint, the bus waits at the new stop. The Waterline episode keeps Iga's appeal in memory for the current visit.

Ewa's v1 record consists of six bytes. The first three are `45 57 01` in hex, the letters EW followed by the version. Byte four holds the next step. Byte five holds Maja's choice. The last byte is the low eight bits of `0xB7 ^ step ^ (choice << 3)`.

| Step code | Next action | Valid choice |
| --- | --- | --- |
| 0 | Talk to Maja in the flat | 0, no decision yet |
| 1 | Find the children at the bakery | 1, private, or 2, on the microphone |
| 2 | Take the sign to the stop | 1 or 2 |
| 3 | Visit the new stop after the drill | 1 or 2 |

Keep these codes when renaming or moving an actor. A replacement for the same stop continues to represent the same checkpoint. Retire a code permanently if its meaning changes. A version that removes a required stop must map the old step to a playable checkpoint and preserve the recorded choice before it can read v1 saves. Version 1 is the only supported format at present.

If an update removes the route sign, Ewa can still guide Lena to the bakery and meet the bus under the awning. The bus stops there on the next visit. Duplicate scene markers or a missing bus or curtain show an error and offer Q to return to the port. The game preserves the existing record in those cases.

The game writes the new record to a unique file alongside the existing save, flushes it, then replaces the old file. A missing save starts a new drill. A malformed record or unknown version shows a warning and protects the file from ordinary progress writes. Confirming a new game explicitly replaces it. The game reads only the named slot, so a temporary file left by an interrupted write cannot take precedence. The save holds the step and choice. Scene actors and their coordinates come from the installed map.

Use `python3 Tools/check_rehearsal_saves.py` on macOS to exercise the production reader and writer on a disposable slot. The test checks the v1 bytes against fixed examples, loads active and completed states, and verifies that corrupt, truncated and future records survive a failed read byte for byte. It also leaves an unfinished temporary file alongside a valid record and checks which one loads.
