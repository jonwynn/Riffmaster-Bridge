# Riffmaster Bridge 0.1.0-beta.1

Created by [@jonw_CH on Twitch](https://www.twitch.tv/jonw_CH).

Riffmaster Bridge lets an Xbox PDP Riffmaster play Clone Hero 1.0 on a Windows x64 PC. It reads the guitar through Microsoft GameInput and supplies one temporary virtual Xbox 360 controller through ViGEmBus. This independent utility supports the Xbox One / Series receiver with USB ID `0E6F:0248`. The Xbox 360 name describes the virtual controller.

**Using Clone Hero 1.1?** Close the bridge and RB4InstrumentMapper. Turn on the guitar, click inside the game and press the three-line Menu button. [Clone Hero 1.1 supports Xbox One instruments directly](https://clonehero.net/2026/04/30/ch-v1.1-release.html).

## Choose your download

Sign in with a GitHub account that has access to this private repository. The [0.1.0-beta.1 prerelease](https://github.com/jonwynn/Riffmaster-Bridge/releases/tag/v0.1.0-beta.1) includes the checksums for both Windows downloads.

| Download | When to use it |
| --- | --- |
| [Windows x64 installer](https://github.com/jonwynn/Riffmaster-Bridge/releases/download/v0.1.0-beta.1/RiffmasterBridge-0.1.0-beta.1-win-x64-Setup.exe) | Set up a new PC. The installer includes the app, guide, Microsoft GameInput 4.1.327 and ViGEmBus setup 1.22.0. |
| [Portable Windows x64 ZIP](https://github.com/jonwynn/Riffmaster-Bridge/releases/download/v0.1.0-beta.1/RiffmasterBridge-0.1.0-beta.1-win-x64.zip) | Use the same app on a PC that already has the shared components. Extract the whole ZIP before launching. |
| [Source code at v0.1.0-beta.1](https://github.com/jonwynn/Riffmaster-Bridge/archive/refs/tags/v0.1.0-beta.1.zip) | Inspect or build the app. The archive includes the SDK files, tests and installer scripts. The two signed dependency installers are separate build inputs. |

The bridge and its outer installer are unsigned. Verify the download before running it. The bundled Microsoft and Nefarius installers retain their publisher signatures.

### Install on a new PC

1. Close games and other mappers. Run the setup file normally. Review the bundled publisher terms and select a folder for the current Windows account.
2. On **Windows components**, select both missing components for the 1.0 bridge. Each optional selection affects the entire PC and prompts for administrator approval. A compatible GameInput installation and an existing ViGEmBus service are skipped. Selecting neither installs just the app. ViGEmBus is a retired kernel driver. Review [the maintainer’s notice](https://docs.nefarius.at/projects/ViGEm/End-of-Life/) before installing it.
3. If Developer Mode is off, the finish page can open Windows Settings. Review [Developer Mode](https://learn.microsoft.com/en-us/windows/advanced-settings/) and enable it only on a PC you have permission to configure. Setup does not alter this setting. The standard Windows Xbox receiver driver, pairing and a free XInput slot are also required. Leave Device Portal and Device Discovery off.
4. If a component requests a restart, restart Windows when convenient. Launch **Riffmaster Bridge** from Start. The four indicators show the current PC status. To add a skipped component, rerun the same setup file. Setup checks whether the driver service exists. The bridge checks whether it can actually open the driver.

If a publisher installer fails or is cancelled, setup reports the problem. A shared component that already finished is left installed. Unattended setup installs the app only. The official component installers are embedded unchanged and extracted temporarily. Windows may require connectivity to validate publishers, apply policies or obtain its own device drivers.

## Play in Clone Hero 1.0

1. Connect the Xbox receiver, turn on the guitar and wait for steady lights on both. Keep the receiver connected even when charging over USB.
2. Close other mappers. Open **Riffmaster Bridge** from Start or double-click the portable `RiffmasterBridge-0.1.0-beta.1-win-x64.exe`. Check the four setup indicators. Use **START HERE.html** for missing components.
3. Click **Start bridge** and approve the Windows prompt for this executable if you trust the source. Only the bridge needs elevation. Tap Green. The fret should light up and the report count should rise.
4. Open the older game normally or return to its main menu. Press the three-line **Menu** button on the guitar. If necessary, press **Space** on the keyboard, choose **Assign Controller** for the intended player and press Green. Windows may call it **Controller (XBOX 360 For Windows)**.
5. Keep the bridge running during play. Minimizing it is fine. Use **Stop bridge** or close the window to release all controls and unplug the virtual controller. Stop it before using a game with native support.

## Setup and scope

The application runs without a separate .NET runtime. The tested Windows 11 PC had Developer Mode enabled, the Xbox Gaming Device driver for the receiver and ViGEmBus setup 1.22.0 (driver 1.21.442.0). This beta checks for the installed Microsoft GameInput runtime 4.1.327 or newer and Developer Mode before starting. The exact minimum version across all Windows builds is unknown.

Only the optional setup wizard offers the two shared packages. The bridge itself never installs them. Check the rules of any competition before using virtual controllers.

One Xbox Riffmaster is supported at a time. The app declines to start if it detects a second matching receiver, a conflicting RB4InstrumentMapper process, or the native SLInput plug-in in a running local Clone Hero installation. If the mapper or native game starts during play, the bridge disconnects the virtual controller. Unplugging the receiver releases it as well. Leave one supported receiver connected to resume automatically. An idle guitar can stop sending updates for long periods. The bridge never invents button changes in response to silence.

## Controls

| Guitar | Virtual Xbox 360 input |
| --- | --- |
| Green, Red, Yellow, Blue, Orange | A, B, Y, X, left bumper |
| Solo frets | Same five colors plus left stick click |
| Strum bar and D-pad | D-pad directions |
| Menu and View | Start and Back |
| Whammy and tilt | Right stick X and positive Y |
| Neck stick and click | Left stick X, Y and click |

The output uses the instrument identifiers and layout from [RB4InstrumentMapper's ViGEm mapping](https://github.com/TheNathannator/RB4InstrumentMapper/tree/3759161c50984420630896b83f1660075ad788ed/RB4InstrumentMapper.Core/Mapping). The Windows slot number and the in-game player number can differ. Home, Share, headset audio, firmware updates, calibration and feedback are outside this bridge's scope.

## Evidence and limits

On one Windows 11 PC, the earlier 3.1 runtime returned no usable background guitar payloads in either permission context. With GameInput 4.1.327 and its v4 background setting, the elevated reader received 90 usable reports while the standard reader received zero in that comparison. Developer Mode remained enabled. Microsoft describes the driver restrictions in [GameInput issue 27](https://github.com/microsoftconnect/GameInput/issues/27).

The timed hardware test of the mapping engine produced 480 submissions, including all five main frets, 38 Up presses, 54 Down presses and the full whammy range. The player confirmed menu and in-song control in the 1.0 tournament build. The controller disappeared at test end.

The packaged desktop application has no gameplay timer. In a separate live check with the game closed, Windows detected one temporary controller and 241 distinct sampled XInput packet numbers, including all five fret buttons and both directions. After **Stop bridge**, all four Windows slots were empty again. These counts include analog movement and cannot establish that every physical input was captured. The tests covered one PC and one receiver.

## Privacy and removal

The app checks local prerequisites and looks for game and mapper processes. It reads matching guitar reports in memory. It has no network client, telemetry, persistent input logs, startup task or game modification. Only an explicit theme change writes the Light preference to `HKCU\Software\RiffmasterBridge`. Windows high contrast takes priority.

Stop the bridge and close its window. For setup, use **Settings → Apps → Installed apps → Riffmaster Bridge → Uninstall**. For the portable package, delete the extracted folder. Both leave shared drivers, the runtime, Developer Mode and any saved theme preference in place.

## Build and verification

Use Windows x64, PowerShell 7.2 or later, Visual Studio with Desktop development with C++, and a Windows 10 or 11 SDK. Run `./build.ps1 -Test` from the source directory. It verifies the report mapping and setup decisions and builds the desktop executable into `release`. Use `-TestOnly` to run just the automated checks. Offline UI previews use the same panel renderer.

For setup, use Inno Setup 6.7.3 with PowerShell 7.2 or newer. After the desktop build, run the following from the source root. The first command retrieves and verifies the official packages. Skip it if those exact inputs already exist.

```powershell
./installer/Get-Redistributables.ps1 -Destination ./installer/redist
./installer/build-setup.ps1 -CompilerPath 'C:\Program Files (x86)\Inno Setup 6\ISCC.exe'
```

The setup build verifies publisher signatures and SHA-256 hashes, compiles a simulation without calls to Windows component installers, checks its file output, and verifies the payloads in the production setup without installing them. Use `-CheckOnly` for a temporary verification build. Test builds and logs are removed automatically. These checks do not test a fresh driver installation or a second PC.

Review [the third-party notices](THIRD-PARTY-NOTICES.txt) before redistribution. The app uses the native ViGEmClient library and the GameInput public header and static library. The portable ZIP excludes Windows drivers, Microsoft's runtime installer, RB4InstrumentMapper and the game. Setup includes the publisher terms for the two shared packages. The unsigned bridge requests administrator access when connecting. Approve the prompt only if you trust the copy you received.

If you enjoy using this tool, or find it useful, please consider subscribing to my Twitch channel. This will help motivate me to make more cool things for you guys! :)
