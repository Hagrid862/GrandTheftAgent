# Mac package upgrade and rollback

Run the check on macOS with two packaged GrandTheftAgent Development apps. Pass the older app first. Both apps must have the same bundle identifier and different package hashes.

```sh
python3 Tools/check_package_update.py \
  "Builds/20261203-234514-u2x3prdy/package/Mac/GrandTheftAgent.app" \
  "Builds/autobus/20261204-001506-81npd02d/GrandTheftAgent.app"
```

The check launches each app offscreen. Each story branch gets a temporary user directory, a settings file and a unique Ewa QA slot. On the old build, the Waterline drive test presses L to select a language. The check reads the value the game wrote to disk. Every later launch must report that it loaded that value from the settings file.

| Selected language and choice | Old build enters with Q and saves at | New build | Old build after rollback |
| --- | --- | --- | --- |
| English, Quiet | Bakery | Restores Quiet and finishes the episode | Loads the Quiet ending |
| Polish, Speak | Return | Restores Speak and finishes the episode | Loads the Speak ending |

The command prints the path to its run directory under `Artifacts/`. The logs record each launch. `result.json` records the app versions, package and executable hashes, profile IDs and save hashes. A pass requires the new build to change the checkpoint file and the old build to preserve the completed file when it reopens it. The temporary profiles are removed after the run.

The recorded local pair passed on December 4, 2026 with bundle versions `60738873.0.2` and `60738873.0.7`. This check switches between existing app bundles. Store installation, channel rollback and Shipping builds need their own tests.
