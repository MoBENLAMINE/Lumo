# Microsoft Store package (MSIX)

`build-msix.ps1` packs the same folder as the installer (`cmake --install`) into `Nilo-<version>.msix`.
The CI job `windows` builds it as the `Nilo-msix` artifact, next to `Nilo-windows-setup`.

The container has no `makeappx` or MSVC, so the script, the manifest (well-formed XML) and the C++ changes are checked by CI only.

- Identity (`mobenlamine.Nilo`, publisher `CN=E28060A2-7CCA-45B2-B1E8-F37AC1565566`, display name `mo_benlamine`)
  comes from the reservation in Partner Center (Store ID 9P2B0DP5D5KK). Do not change it.
- The package is unsigned. The Store signs it on submission. A local install of it needs a test certificate.
- `Assets/` was made from `packaging/lumo.ico` (256 px). Replace the PNGs with a proper design when there is one.

## Done in code (checked by CI only)

`src/Packaged.cpp` tells a Store package from a normal install (`GetCurrentPackageFullName`).

1. **Start with Windows.** In a package, `Shell::autostart` uses the `NiloStartup` startup task
   (`src/StartupStore.cpp`, WinRT `StartupTask`) declared in the manifest. The normal install still uses the
   `HKCU\...\Run` value. The first time, Windows shows its own prompt.
2. **Hook path.** In a package the hook goes to `%USERPROFILE%\.claude\nilo\nilo-hook.exe`, not to the
   version-named install folder or to AppData (AppData writes are redirected for packaged apps, so Claude Code
   would never find the file). At each start the app refreshes that copy when the settings point to it.
3. **Updates.** The GitHub update check is off in a package, and the Updates page says the Store updates Nilo.

## Still open

- **Two copies.** The installer copy (`%LOCALAPPDATA%\Programs\Nilo`) and the Store copy both write
  `~/.claude/settings.json`. Whichever ran last wins. Decide whether the Store build should leave the hook alone
  when the installer copy is present.
- **Verify on Windows:** that the startup task turns on from the app (and that Windows' prompt doesn't block the
  UI, since `StartupStore` waits for WinRT calls on the UI thread); that a Store update keeps the hook working;
  that `~/.claude` writes from a package land in the real folder.
- **runFullTrust justification.** Partner Center asks why a desktop app needs full trust. The app is a
  classic Qt/C++ program with a named pipe, a hook and Windows audio, media and notification APIs. Explain it
  there in those words.

Store rules change: confirm the current requirements in Microsoft's documentation before submitting.
