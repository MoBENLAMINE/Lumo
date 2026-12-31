# Microsoft Store package (MSIX)

`build-msix.ps1` packs the same folder as the installer (`cmake --install`) into `Nilo-<version>.msix`.
The CI job `windows` builds it as the `Nilo-msix` artifact, next to `Nilo-windows-setup`.

- Identity (`mobenlamine.Nilo`, publisher `CN=E28060A2-7CCA-45B2-B1E8-F37AC1565566`, display name `mo_benlamine`)
  comes from the reservation in Partner Center (Store ID 9P2B0DP5D5KK). Do not change it.
- The package is unsigned. The Store signs it on submission. A local install of it needs a test certificate.
- `Assets/` was made from `packaging/lumo.ico` (256 px). Replace the PNGs with a proper design when there is one.

## Not checked yet (needs a Windows machine or the CI run)

`makeappx` and the Windows SDK are not in this container, so the script and manifest are only checked as text
(the manifest is well-formed XML). Check the CI run first. Then check these before the first submission.

1. **Start with Windows.** `src/Shell.cpp` writes `HKCU\...\Run`. A packaged app's registry writes go to the
   package's own registry, so the setting would look on but do nothing. The Store way is a `windows.startupTask`
   extension in the manifest, switched on from code with `StartupTask`. Not done here.
2. **Hook path.** `~/.claude/settings.json` points at `lumo-hook.exe` in the install folder. For the Store
   build that folder is under `C:\Program Files\WindowsApps\` and its name changes with each version. The app
   re-installs the hook on start (`src/main.cpp`, `installer.prepare`), which should fix the path, but check it
   after an update.
3. **Two copies.** The installer copy (`%LOCALAPPDATA%\Programs\Nilo`) and the Store copy both write the same
   hook and the same startup value. Whichever ran last wins. Decide whether the Store build should refuse to
   touch the hook when the installer copy is present.
4. **Self-update.** `src/Updates.cpp` checks GitHub releases for a new version. Store policy and the Store's own
   updates make that unwanted in the Store build. Turn it off for the Store build.
5. **File writes.** The app writes under `~/.claude` and `%APPDATA%`. Check that packaged writes land where
   Claude Code reads them (`%USERPROFILE%\.claude\settings.json`), not in the package's private folder.
6. **runFullTrust justification.** Partner Center asks why a desktop app needs full trust. The app is a
   classic Qt/C++ program with a named pipe, a hook and Windows audio, media and notification APIs. Explain it
   there in those words.

Store rules change: confirm the current requirements in Microsoft's documentation before submitting.
