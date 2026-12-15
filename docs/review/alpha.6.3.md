# PBZMC 0.1.0-alpha.6.3 file review

[Source tag](https://github.com/fjdsjd/pbz-mc/tree/v0.1.0-alpha.6.3) · [Release and checksums](https://github.com/fjdsjd/pbz-mc/releases/tag/v0.1.0-alpha.6.3) · [Nexus mod 374](https://www.nexusmods.com/phantombladezero/mods/374?tab=files)

This release adds Steam build 26936481 (CL-304629). The preflight executable and the in-game bridge now share [the same host checks](../../native/json_bridge/host_build.hpp). The previous two registered builds remain supported. The mod does not replace PBZ.exe.

| Public archive | Bytes | SHA-256 |
| --- | ---: | --- |
| PBZMC-0.1.0-alpha.6.3-win64.zip | 11475968 | `c881ba030568d06596f96f76a59e7e07e2ecd6802c2c7099064f5523b2df9cb2` |
| PBZMC-0.1.0-alpha.6.3-win64-offline-cache.zip | 10364383 | `abf5e924cee80928452f6b87a719ccc445507f26d7dd2c680a08d95b32a7952b` |

The standard package can download [pinned tools](../../distribution/toolchain.lock.json) and [resource inputs](../../distribution/asset-recipes/sources.lock.json) over HTTPS for local conversion. The offline installer checks an existing player-provided cache and stops if it is incomplete. Both archives contain the same 281 runtime files. Neither contains original game assets, player saves or account settings.

| Native component | Purpose | SHA-256 |
| --- | --- | --- |
| [dwmapi.dll](../../native/launcher_proxy) | Forwards Windows DWM calls. Enables UE4SS for the current game process only when launched with `--pbzmc`. The disable flag takes priority. | `7d8065309e4f94159292852a0c4f06a7fa732dc70f12f5f7eae0b2c7b658bc1e` |
| [PBZMCJsonBridge/dlls/main.dll](../../native/json_bridge/main.cpp) | Connects Lua gameplay to the game through UE4SS, including input, saves and combat hooks. | `97781dfe2e868cc0d2e58b04db89988aaf47890e2c520f5dea8a5a676162b267` |
| [Check-PBZHost.exe](../../native/json_bridge/check_host.cpp) | Reads the selected game executable and verifies the native locations without starting the game. | `ac3a4f8b82d1a377dd110abe6a4638756a132178ae88b5dc975210670d7565f9` |
| [UE4SS.dll](https://github.com/KintaroModding/ue4ss/tree/cdbc0b66) | Upstream PBZ mod loader, unchanged from the pinned release. | `c273e7228687b647226fd63d7ca65888d313ece6be18996ec1320d00a5efe1f8` |

## Build and verify

Use Windows x64, Windows PowerShell 5.1, Python 3.12, Git, Visual Studio C++ Build Tools with MASM and the Windows SDK. Download `phantombladezero_ue4ss_v3.0.1-1183-gcdbc0b66.zip` from the [upstream release](https://github.com/KintaroModding/ue4ss/releases/tag/v3.0.1-1183-gcdbc0b66). The bridge build fetches and verifies the pinned SDK and fmt archives.

```powershell
git clone --branch v0.1.0-alpha.6.3 --depth 1 https://github.com/fjdsjd/pbz-mc.git
Set-Location pbz-mc
git rev-parse HEAD
$archive = Read-Host 'Path to the downloaded UE4SS ZIP'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne '5328f91d13bd93f080fafae9e7c07790ae838d65e94545831d6676c4c1870d4d') {
    throw 'Unexpected upstream archive'
}
Expand-Archive -LiteralPath $archive -DestinationPath build/loader
& ./native/launcher_proxy/build.ps1
& ./native/json_bridge/build-portable.ps1
python tools/check_launcher.py
python tools/package_release.py --loader build/loader --version 0.1.0-alpha.6.3 --output build/review-standard
python tools/check_release.py build/review-standard/stage --installer-test
python tools/package_offline.py --release build/review-standard/stage --cache-only --output build/review-cache
python tools/check_release.py build/review-cache/stage --installer-test
```

The checksums above identify the distributed files. Compiler versions, timestamps and working tree line endings can affect rebuilds. Compare the individual files and their sources when diagnosing differences. The launcher and installer tests use isolated fixtures. The three registered executable files passed read-only checks on disk and as mapped images. This release was not playtested in a live game session.
