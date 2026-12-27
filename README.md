# Riffmaster Bridge 0.1.0

Created by [@jonw_CH on Twitch](https://www.twitch.tv/jonw_CH).

Use one **Xbox PDP Riffmaster** in **Clone Hero 1.0** on Windows x64. The bridge reads the guitar’s wireless receiver through Microsoft GameInput and gives the game a temporary Xbox 360 controller. It works with the Xbox One / Series receiver marked by USB ID `0E6F:0248`.

> **Playing Clone Hero 1.1?** [The game supports the Xbox Riffmaster directly.](https://clonehero.net/2026/04/30/ch-v1.1-release.html) Leave the bridge and RB4InstrumentMapper closed, click inside the game and press the guitar’s three-line **Menu** button.

## Download for Windows x64

| Download | Choose this if… |
| --- | --- |
| **[Windows installer](https://github.com/jonwynn/Riffmaster-Bridge/releases/download/v0.1.0/RiffmasterBridge-0.1.0-win-x64-Setup.exe)** | You’re setting up a new PC. The wizard includes the app, offline guide and optional installers for GameInput and ViGEmBus. |
| **[Portable ZIP](https://github.com/jonwynn/Riffmaster-Bridge/releases/download/v0.1.0/RiffmasterBridge-0.1.0-win-x64.zip)** | You already have both Windows components. Extract the whole ZIP and open `RiffmasterBridge-0.1.0-win-x64.exe`. |
| [Source code](https://github.com/jonwynn/Riffmaster-Bridge/archive/refs/tags/v0.1.0.zip) | You want to inspect the code or build the app yourself. |

The [0.1.0 release page](https://github.com/jonwynn/Riffmaster-Bridge/releases/tag/v0.1.0) lists SHA-256 checksums for both Windows downloads. The bridge and its installer are unsigned. The two bundled component installers retain their publisher signatures. Only run a copy you trust.

## Play in Clone Hero 1.0

1. **Pair the guitar.** Plug in the Xbox Riffmaster receiver, turn on the guitar and wait for both lights to stay steady. Leave the receiver connected even when using a charging cable.
2. **Open Riffmaster Bridge.** Close RB4InstrumentMapper and any copy of Clone Hero 1.1. Use the Start menu shortcut or the extracted portable app. Check the four indicators. If one needs attention, see [Windows setup](#windows-setup).
3. **Click Start bridge.** Approve the administrator prompt for the bridge. Keep the game at normal permissions. Tap Green and check that the fret lights up in the app and the report count increases.
4. **Join the game.** Open Clone Hero 1.0, click inside the main menu and press the guitar’s three-line **Menu** button. If the menu does not respond, press **Space** on the keyboard, choose **Assign Controller** for your player and press Green.
5. **Leave the bridge running.** You can minimize it while playing. When finished, click **Stop bridge** or close the window to release the inputs and remove the virtual controller.

![Bridge running with all four setup checks passing, three frets and Down active, and the report count visible](docs/bridge.png)

*The preview uses simulated inputs. Your XInput slot and report count will vary.*

## Windows setup

The installer supports x64 Windows builds starting at 10.0.19041. Hardware testing covered Windows 11 x64 and Clone Hero 1.0.0.4080 Tournament. A free XInput slot is required. The app runs without a separate .NET runtime.

| Indicator | What to check |
| --- | --- |
| Xbox receiver | Use one Xbox One / Series PDP Riffmaster receiver with the Windows Xbox Gaming Device driver. The Xbox 360 name in Windows refers to the virtual controller. PlayStation models and generic Xbox 360 receivers are unsupported. |
| GameInput | The bridge checks for Microsoft GameInput **4.1.327 or newer**. The installer includes 4.1.327. Keep a newer installed version. |
| Developer Mode | This release checks that [Windows Developer Mode](https://learn.microsoft.com/en-us/windows/advanced-settings/) is on for background input. Setup can open Settings. Only enable it on a PC you have permission to configure. Leave Device Portal and Device Discovery off. |
| ViGEmBus | This [retired kernel driver](https://docs.nefarius.at/projects/ViGEm/End-of-Life/) creates the temporary controller. Review the maintainer’s notice before installing it. The wizard includes setup 1.22.0. If Windows blocks the driver, leave security protections enabled. |

**On a new PC**, close games and controller mappers. Run the installer normally, review the terms and choose which missing packages to install on **Windows components**. The bridge installs for your account. Each selected component requires administrator approval and affects the whole PC. Selecting neither installs the app and guide alone. Restart Windows if a component requests it.

Setup skips a compatible runtime or a registered ViGEmBus service. The app tests the actual driver connection when it starts the bridge. Rerun setup to add a skipped component. If one component fails or you cancel, previously completed components stay installed. For manual setup and links to the original publishers, open [START HERE.html](START%20HERE.html) in your downloaded folder.

**Upgrading from the beta** — Close the old app before running setup. For a portable upgrade, extract into a new folder. Check for **0.1.0** in the bottom-right corner if you launch from an older shortcut.

## Troubleshooting

| Symptom | Next check |
| --- | --- |
| Both lights are steady but the report count stays at zero | Tap a fret. A resting guitar can be silent. Check the four indicators and restart the bridge after correcting any missing component. |
| Green lights up in the bridge but the game ignores it | Assign the controller in the game with **Space**. It may appear as **Controller (XBOX 360 For Windows)**. The Windows slot number and in-game player number can differ. |
| The bridge stops when another app opens | The bridge disconnects if it detects RB4InstrumentMapper or a running local Clone Hero build with the native SLInput plug-in. Use one input method at a time. |
| The receiver was unplugged | The virtual controller is released. Reconnect one matching receiver and let the guitar pair again. Check the report count and reassign the player if needed. |

For more help, [open a public issue](https://github.com/jonwynn/Riffmaster-Bridge/issues/new/choose). Include the app, game and Windows versions, the four indicator results and what happened when you tapped Green. Remove names, account details, serial numbers and local paths. Avoid full logs and desktop screenshots.

## Controls

| Guitar | Virtual Xbox 360 input |
| --- | --- |
| Green, Red, Yellow, Blue, Orange | A, B, Y, X, left bumper |
| Solo frets | Same five colors plus left stick click |
| Strum bar and D-pad | D-pad directions |
| Menu and View | Start and Back |
| Whammy and tilt | Right stick X and positive Y |
| Neck stick and click | Left stick X, Y and click |

The mapping follows [RB4InstrumentMapper’s ViGEm layout](https://github.com/TheNathannator/RB4InstrumentMapper/tree/3759161c50984420630896b83f1660075ad788ed/RB4InstrumentMapper.Core/Mapping). The bridge does not provide Home, Share, headset audio, calibration, feedback or firmware updates. Check tournament rules before using a virtual controller.

## Privacy and removal

The bridge checks local Windows components and looks for running game and mapper processes. Guitar reports stay in memory. The app has no telemetry, network client, input log, startup task or game patch. An explicit theme change saves the Light preference in `HKCU\Software\RiffmasterBridge`. Windows high contrast takes priority.

Stop and close the bridge. For an installed copy, use **Settings → Apps → Installed apps → Riffmaster Bridge → Uninstall**. For a portable copy, delete the extracted folder. Both methods leave the shared runtime, driver, Developer Mode setting and any saved theme preference in place.

## Development

Read the [build instructions and test results](docs/BUILDING.md), [changelog](CHANGELOG.md) and [third-party notices](THIRD-PARTY-NOTICES.txt). Riffmaster Bridge is an independent utility.

If you enjoy using this tool, or find it useful, please consider subscribing to my Twitch channel. This will help motivate me to make more cool things for you guys! :)
