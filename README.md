# SOS Extension 1.0.0

SOS Extension expands the Papyrus and native APIs of Schlongs of Skyrim AE-NG 4.0.0. It builds a replacement `SchlongsOfSkyrim.dll` with API version 4.1.0 (`40100`). The base mod provides the game plugins and assets. Existing consumers can keep using the AE-NG actor API. Mods written for older versions of SOS may need a compatibility patch. Start a new game when migrating from SOS Legacy/TNG Compat.

[Installable release on LoversLab](https://www.loverslab.com/files/file/53537-extension-schlongs-of-skyrim/)

## API

[Papyrus declarations](Papyrus/SOSAE_SKSE.psc) · [C++ consumer header](src/SOSAE_API.h)

Resolve the native extension exports with `SOSAE_API::ResolveExtension()` after SKSE `kDataLoaded` and check each function pointer before calling it. Pass FormIDs from the current load order. The native name-list function uses LF separators and returns the required byte count excluding the terminating NUL. Allocate one extra byte for the terminator.

| Operation | Behavior |
| --- | --- |
| `GetAddonNames()` | Lists addons in SOS sort order, including disabled addons with an existing Armor form. |
| `GetAddonArmor(name)` | Returns the addon's Armor form, or `None` in Papyrus / `0` in the native API. |
| `SetAddonEnabled(name, enabled)` | Persists availability in `SOS_AddonData.json` and preserves race rules. Disabling an addon releases its assignments and excludes it from distribution and forced assignment. |
| `SetAddonRaceRule(name, race, rank, chance, enabled)` | Persists a rule used for future assignments. Nonpositive rank selects uniformly, positive rank is limited to 1–20, and chance to 0–100. Rebuilding the JSON in the SOS settings recreates the rules from plugins. |
| `IsArmorRevealing(armor)` | Reads the effective SOS policy for slot-32 armor. An unambiguous keyword takes priority, otherwise SOS uses the resolved slot-52 state. |
| `SetArmorRevealing(armor, revealing)` | Queues an override for eligible slot-32 armor with a plugin EditorID. A successful return means the change was accepted for processing. Wait for the game-thread update before reading it back. |

## Build the native DLL

Use a Windows x64 host with Git, vcpkg, [CMake 4.2 or later](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html), and Visual Studio 2026 with Desktop development with C++ and the Windows SDK. The release used MSVC 19.51.36260.0 and SDK 10.0.26100.0. Set `VCPKG_ROOT` to your vcpkg checkout with `vcpkg.exe` bootstrapped. Run these PowerShell commands from the repository root.

```powershell
git clone https://github.com/heathbrownkeyworks/MeridianUI.git build/deps/MeridianUI
git -C build/deps/MeridianUI checkout --detach 5707877322c85a1bd1c2e3309487f266d0647ca9
git clone https://github.com/brofield/simpleini.git build/deps/simpleini
git -C build/deps/simpleini checkout --detach 09c21bda1dc1b578fa55f4a005d79b0afd481296
git clone https://github.com/nlohmann/json.git build/deps/json
git -C build/deps/json checkout --detach 55f93686c01528224f448c19128836e7df245f72

$overlay = (Resolve-Path build/deps/MeridianUI/overlay_ports).Path
$headers = (Resolve-Path build/deps).Path
$packages = Join-Path $headers 'vcpkg_installed'
& "$env:VCPKG_ROOT/vcpkg.exe" install --triplet=x64-windows-static `
    "--overlay-ports=$overlay" "--x-install-root=$packages"
if ($LASTEXITCODE -ne 0) { throw 'Dependency installation failed.' }
cmake -S . -B build/native -G 'Visual Studio 18 2026' -A x64 `
    "-DCMAKE_PREFIX_PATH=$packages/x64-windows-static" "-DSOS_HEADER_DEPS=$headers"
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
cmake --build build/native --config Release
```

The output is `build/native/Release/SchlongsOfSkyrim.dll`. The pinned [MeridianUI overlay](https://github.com/heathbrownkeyworks/MeridianUI/tree/5707877322c85a1bd1c2e3309487f266d0647ca9/overlay_ports/commonlibsse-ng) builds CommonLibSSE-NG 7.4.0 from [commit `9b17b42`](https://github.com/alandtse/CommonLibSSE-NG/tree/9b17b42fc9db23aea2b60f92690e778784e612b1). This revision supplies `CrosshairPickData::GetActiveTarget()`. The CMake build is the release build path. `xmake.lua` is retained from the source snapshot.

## Build the Papyrus script

Install the Skyrim Special Edition Creation Kit. Copy `PapyrusCompiler.exe`, `PapyrusAssembler.exe` and their accompanying DLLs from the Creation Kit's `Papyrus Compiler` directory to `build/papyrus/tools`. If the base-game script sources are archived, extract them into a local include directory. Set `$includes` to the directory containing `Actor.psc`, `Armor.psc`, `Race.psc` and `TESV_Papyrus_Flags.flg`.

```powershell
$includes = (Resolve-Path '<path-to-Creation-Kit-script-sources>').Path
$source = (Resolve-Path Papyrus).Path
$papyrusBuild = (Resolve-Path build/papyrus).Path
$tools = Join-Path $papyrusBuild 'tools'
$out = Join-Path $papyrusBuild 'out'
New-Item -ItemType Directory -Force $out | Out-Null

$clrConfig = '<configuration><startup useLegacyV2RuntimeActivationPolicy="true"><supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.0"/></startup></configuration>'
Set-Content -Encoding ascii -Path "$tools/PapyrusCompiler.exe.config" -Value $clrConfig
Set-Content -Encoding ascii -Path "$tools/PapyrusAssembler.exe.config" -Value $clrConfig

$compileLog = Join-Path $papyrusBuild 'compile.log'
& "$tools/PapyrusCompiler.exe" "$source/SOSAE_SKSE.psc" "-i=$source;$includes" `
    "-f=$includes/TESV_Papyrus_Flags.flg" "-o=$out" 2>&1 | Tee-Object -FilePath $compileLog
if ($LASTEXITCODE -ne 0 -or !(Test-Path "$out/SOSAE_SKSE.pex")) {
    throw 'Papyrus compilation failed.'
}
```

The game uses the DLL under `Data/SKSE/Plugins` and `SOSAE_SKSE.pex` under `Data/Scripts`. When distributing the Papyrus source for other mod authors, place `SOSAE_SKSE.psc` under `Data/Source/Scripts`.

## Credits and license

SOS AE-NG by **SpongeBobHentaiSimulator**, based on [upstream commit `a4185a5`](https://github.com/SpongeBobHentaiSimulator/Schlongs-of-Skyrim-AE-NG/commit/a4185a57ee394601b7822216338ae9350f9ee565). SOS Extension by **EvilCreator**. The original copyright and permission notice are in [LICENSE](LICENSE).
