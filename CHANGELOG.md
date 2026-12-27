# Changelog

## [0.1.0](https://github.com/jonwynn/Riffmaster-Bridge/releases/tag/v0.1.0) — 2026-12-27

- Published the Windows x64 installer and portable app as 0.1.0. Updated the Windows file details, in-app version and download names. The release uses the same controller mapping, connection checks and input handling as 0.1.0-beta.1.
- Added public download links, an illustrated setup walkthrough, troubleshooting steps and guidance for sharing a support request without personal details.
- Included the app preview and build and test notes in both downloads. Added build checks for Windows release metadata and verified the offline documentation in setup simulations.
- Added a portable packaging script that selects seven files, checks each archived file and refuses to replace an existing ZIP. Added a public support form.

## [0.1.0-beta.1](https://github.com/jonwynn/Riffmaster-Bridge/releases/tag/v0.1.0-beta.1) — Prerelease

- Added Xbox Riffmaster input for legacy Clone Hero using GameInput v4 and one ViGEmBus Xbox 360 controller.
- Added a receiver and driver check, installed runtime detection, Developer Mode status and guidance for the native Clone Hero 1.1 path.
- Added live fret, strum, Menu, View, whammy and tilt indicators. A report count and XInput slot help distinguish detection from actual input.
- Added cleanup on stop, shutdown, suspend and receiver disconnection. The portable app has no test timeout.
- Added dark and light modes, Windows high contrast support and an offline setup guide.
- Verified the mapping engine in the 1.0.0.4080 tournament package, including song play. Confirmed live fret and strum input and virtual controller removal in the standalone desktop build with the game closed.
- Packaged the unsigned x64 app with a setup guide, third-party notices and a separate source archive.
- Added an offline current-user setup option with the signed Microsoft GameInput 4.1.327 and ViGEmBus 1.22.0 installers. Setup offers missing components individually and leaves Developer Mode under the user's control. The portable app remains unchanged.
- Added checks for package integrity, installed components, consent, cancellation, errors, missing registration and restart requests. Publisher installer outcomes are simulated in these checks.
- Linked the Windows installer, portable ZIP and tagged source from the README. Preserved the original line endings of the packaged SDK files and the checksum-verified driver license in Git.
