# Mac package upgrade and rollback

## Prepare and verify a release

Before packaging a fresh checkout, use the last released app for the same channel and configuration. Run the prepare command in the checkout that will run UAT. This example uses Shipping.

```sh
previous="/path/to/previous/GrandTheftAgent-Mac-Shipping.app"
python3 Tools/mac_package_version.py prepare "$previous" --engine "/Users/Shared/Epic Games/UE_5.9"
```

The command reads the engine changelist and seeds the ignored `Build/Mac/<checkout basename>.PackageVersionCounter`. On the same changelist it uses the highest counter in the previous app, the checkout counter and the checkout's generated config. It then runs UE's version script to increment the counter and write `Intermediate/Build/Versions.xcconfig`. A newer engine changelist starts above every bundle from the previous series. An older changelist fails preparation.

Run the usual Mac UAT package and archive step into a fresh output directory. Compare the archived app against the same previous release.

```sh
python3 Tools/mac_package_version.py verify "$previous" "/path/to/new/archive/Mac/GrandTheftAgent-Mac-Shipping.app"
```

Verification requires matching bundle identifiers and game configurations and a strictly newer numeric `CFBundleVersion`. UAT may increment the counter again. Use the version in the archived app for the release record.

## Check saves across Development packages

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

On December 4, 2026, both local Development pairs passed the save and language checks. The first pair went from `60738873.0.2` to `60738873.0.7`. The second went from `60738873.0.7` to `60738873.0.4` in a separate checkout. The Shipping candidate also regressed from `60738873.0.8` to `60738873.0.5`. Both regressions fail the archive version check.

The Development runs launched existing bundles against the same save slot. Installing an update and rolling it back through a distribution channel still require a test through that channel.

Prepare local release candidates one at a time. Use the most recently accepted app as the previous version and verify again just before replacing it. Each checkout has its own counter. The package SHA-256 identifies a specific build.
