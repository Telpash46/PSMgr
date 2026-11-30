# PSMgr Inno Setup installer

`PSMgr.iss` builds `PSMgr-setup.exe` from the deployed `build-mingw` folder.

The installer:

- installs per user into `%LOCALAPPDATA%\Programs\PSMgr`;
- does not require admin rights;
- creates Start Menu and optional desktop shortcuts;
- leaves `%APPDATA%\PassVault\vault.sqlite` and registry settings untouched;
- allows the in-app updater to replace files without elevation.

`psmgr.ico` is generated from `resources/logo.png` and used for the installer,
Start Menu shortcut, desktop shortcut and uninstall entry.

## Build manually

```powershell
& 'C:\Users\Pavel\AppData\Local\Programs\Inno Setup 6\ISCC.exe' `
  'D:\coding\pmgr\PSMgr\passwdmgr-cpp\installer\PSMgr.iss'
```

If Inno Setup is not installed:

```powershell
winget.exe install --id JRSoftware.InnoSetup --accept-source-agreements --accept-package-agreements
```

Normally you do not need to run this manually — `..\package-release.ps1`
builds both the portable ZIP and the installer and updates `version.json`.

When changing the release version, update both:

- `..\src\AppVersion.h`
- `PSMgr.iss` (`AppVersion` and `AppVersionFull`)
