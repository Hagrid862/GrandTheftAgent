# Mission state in Brzegowo

## Iga at the appeals office

The player controller sends movement and interaction input to the possessed pawn and the active game mode. PortPerson owns the walking capsule and camera. PortVan owns the moving vehicle, its speed and steering. PortGame checks whether Iga can reach an exit and transfers possession only when the capsule has room. The HUD reads the same check for its exit prompt.

PortGame owns the chapter, current conversation, appeal and the set of completed mission sites for this run. Finishing the office conversation records `Grobla.Window`. Reading the plate at B-14 records `Grobla.Door`. Both names belong to the Waterline session. Repeating an interaction at a completed site cannot add another completion. Starting the episode again clears both sites.

The map recipe places two instances of the same Blueprint. The author assigns each an ID independently of its actor label and coordinates. On reload, each instance asks PortGame about its own ID. PortGame shows the receipt when the office has accepted the appeal. Unloading the office releases its actors while the game mode continues to hold the appeal. A fresh process starts this episode at the offer.

The editor checks the IDs in all loaded port levels after reopening the generated map. An empty ID, a second use of an ID, or a missing required site fails verification. The error for a duplicate names both actors. The check creates a second window marker with the same ID in memory to exercise this failure, then removes it without saving.

## Ewa during the evacuation drill

RehearsalControls handles input for Ewa. The drill reuses PortPerson for movement, PortSpeech for spoken lines and the same language preference used in Waterline. RehearsalGame owns the conversation, Maja's choice and the current stop. The HUD reads these values. Finishing a scene advances the drill. Looking at the old timetable leaves the current objective active.

The persistent record belongs to the drill. RehearsalProgress stores the checkpoint and Maja's choice. RehearsalGame uses them to place the sign, the children and the bus when the player returns. The checkpoint does not contain actor paths or positions. If reading the file fails, the game preserves the existing record and displays a save warning. QA sessions use their own slots.

## Working on either episode

Edit dialogue and prompts in the English and Polish string tables. Change level placement in the Python recipe and interaction rules in the C++ game mode. To change one site's appearance, preserve its mission ID and verify both outcomes of its episode. A new persisted meaning needs its own value or a migration in RehearsalProgress. A streamed actor must be able to recover its appearance after it is created again.

Run the map generation and reopen check with `python3 Tools/build.py --prepare`. The Waterline regression runs with `--drive-test`. It operates the controls through both story branches and checks the address, office receipt and restart. The drill regression checks Maja's two choices, a detour across the bridge, the moved stop and a fresh-process resume.

## Prototype checks on macOS, 3 December 2026

On the M3 Ultra, the packaged Waterline drive at gameplay revision `afa00c5` passed both branches in English and Polish. Each run left Grobla once with an active address lookup and again after the receipt. At each return the check counted completions for both instances. Each language also passed the blocked-door test and produced eight screenshots. The editor rejected an extra window marker in the persistent level while the original marker lived in the streamed level.

The Ewa package tested on 3 December opened the drill with Q from the first Waterline conversation. Each of the four language and microphone-choice combinations reached the moved stop. A fresh process resumed the same slot and found the recorded choice, the sign and the waiting bus. The procedure and the blank observation sheet for three people seeing the district for the first time are in [Ewa's playtest](brzegowo-2123/proba-ewy-macos.md).

The new source check reads the same dialogue entries as both episodes and checks their English and Polish text. On a copy of the combined episode data, a valid run took 86 ms. Removing `Choice` or `Continue` from the rehearsal table made the command name the missing key and its HUD caller in 4 ms each. For comparison, map generation and reopening alone took over a minute in the clean integration checkout. Run `python3 Tools/port_data.py` before starting an editor build.
