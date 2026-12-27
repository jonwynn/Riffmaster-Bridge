# Building and testing Riffmaster Bridge 0.1.0

Use the [source for v0.1.0](https://github.com/jonwynn/Riffmaster-Bridge/archive/refs/tags/v0.1.0.zip) on Windows x64. Run the commands from the source root in PowerShell 7.2 or newer. Install Visual Studio with **Desktop development with C++**, the x64 MSVC toolchain and a Windows 10 or 11 SDK. Building or testing the mapping does not require a guitar.

## Desktop and portable package

```powershell
./build.ps1 -Test
./tools/build-portable.ps1
```

The first command checks report decoding, button combinations, analog ranges and the decisions behind the setup indicators. It builds the desktop executable in `release` and checks the product version, file version, original filename and Windows prerelease flag. Use `./build.ps1 -TestOnly` to run the checks without writing a desktop executable.

The second command packages the x64 executable, offline guide, README, changelog, third-party notices, preview and this document. The script compares the SHA-256 of each ZIP entry with its source and refuses to overwrite an existing archive. It does not collect other files in the release folder.

For an offscreen preview, run `./build.ps1 -TestOnly -Render`. The test renderer uses synthetic controller data and emits six PNGs as Base64 text. It creates no virtual controller.

## Windows installer

Use Inno Setup 6.7.3. Build the desktop executable first. The repository includes the SDK and client files used to compile the app. The two redistributable packages are separate, signed build inputs.

```powershell
./installer/Get-Redistributables.ps1 -Destination ./installer/redist
./installer/build-setup.ps1
```

The download command expects a new destination. If you already have the pinned files, skip that command. The setup build checks their SHA-256 hashes and publisher signatures before compiling. Use `-CompilerPath` with the path to `ISCC.exe` for a non-default Inno Setup installation.

The build runs 13 simulated setup cases covering component selection, existing installations, cancellation, errors, missing registration and restart requests. It verifies the installed files in each successful simulation. A separate check of the production bundle verifies the embedded desktop app and both publisher installers without running them. Use `-CheckOnly` to perform these checks without keeping a setup executable. An unattended installation of the production package installs the app and documentation only.

## How it works

- The desktop checks the Xbox receiver, installed GameInput runtime, Developer Mode and ViGEmBus. The bridge also looks for RB4InstrumentMapper and the native SLInput plug-in in a running local Clone Hero build to avoid double input.
- The elevated bridge reads GameInput v4 raw report `0x20` for the supported receiver. The decoder accepts 28- and 32-byte payloads, combines the main and solo fret masks and maps the buttons and axes to Xbox 360 controller fields.
- ViGEmClient submits the mapped reports to a temporary ViGEmBus controller. The report count measures successful submissions. One physical movement can produce several reports. The strum counters track changes into the Up and Down states.
- Stopping the bridge releases the controls and removes the virtual controller. Unplugging the receiver also releases it. Silence alone is normal while the guitar rests.

## What was tested

The live checks below used one Windows 11 x64 PC, one Xbox PDP Riffmaster receiver, Developer Mode and ViGEmBus setup 1.22.0 with driver 1.21.442.0. They were performed during development of 0.1.0-beta.1. The 0.1.0 release keeps the same input and controller code. The release build received fresh automated and packaging checks.

| Check | Observed result |
| --- | --- |
| Background input | The older GameInput 3.1 runtime returned no usable reports in the comparison. With 4.1.327 and the v4 background setting, the elevated reader received 90 usable reports and the standard reader received zero. Developer Mode remained enabled. This does not establish an exact minimum for every Windows configuration. See [Microsoft’s input discussion](https://github.com/microsoftconnect/GameInput/issues/27). |
| Clone Hero 1.0.0.4080 Tournament | The timed bridge test produced 480 submissions, including all five main frets, 38 Up presses, 54 Down presses and the full whammy range. Menu control and in-song play worked. The controller disappeared when the test ended. |
| Desktop app with the game closed | Windows detected one temporary controller and 241 distinct sampled XInput packet numbers. The five frets and both strum directions registered. After **Stop bridge**, all four slots were free. |

These measurements cannot prove that every physical input arrived. A fresh driver installation on a second PC remains unverified. The separate hardware test program in the source tree has a timer and writes a local `session.txt` summary. Neither Windows download includes that test program. The desktop bridge has no gameplay timer or input log.

Review the [third-party notices](../THIRD-PARTY-NOTICES.txt) for dependency attributions and publisher terms.
