# PassVault

PassVault is a Qt 6 / C++17 desktop password manager with end-to-end encrypted sync through a small server deployed to Vercel. It works like a wallet: on first run you create a vault and get a **12-word BIP-39 recovery phrase**, confirm a few words from it, optionally add a **cloud password**, and then unlock the vault with the phrase each time you open the app. From there you add, edit, search, copy, generate and delete entries; locking hides everything again until the phrase is entered.

## Security notes

- The seed (recovery phrase) and the derived master key **never leave the device**. Nothing about them is sent to the server or written to the local database.
- The server stores **only ciphertext records and the wrapped vault key**. It never sees plaintext entries.
- The cloud password is optional. It wraps the vault key with scrypt/AES-GCM so the server alone cannot use it. **It cannot be recovered** if forgotten; you need both the phrase and this password on a new device.
- The account id is a **bearer token**: anyone who has it can read and write your encrypted vault. **HTTPS is mandatory** — never point the app at a plain `http://` server.

## Build on Windows

1. Install Qt 6 with the MSVC 2019 or 2022 build (components **Widgets**, **Network**, **Sql**) via the Qt Online Installer, and install OpenSSL 3 (matching x64/MSVC).
2. Configure and build:

   ```powershell
   cmake -S . -B build -A x64 -DCMAKE_PREFIX_PATH=<Qt>\<msvc>
   cmake --build build --config Release
   ```

   Example prefix: `C:\Qt\6.6.3\msvc2019_64`. The executable is `build\Release\PassVault.exe`.

Alternatively use the included `vcpkg.json` manifest with the x64-windows triplet:

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE=<vcpkg>\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
```

vcpkg **builds Qt from source and is slow**; the Qt Online Installer is the faster option.

### Minimal MSYS2/MinGW build (verified)

This is the fastest way to get a runnable exe without the Qt Online Installer:

```powershell
# One time: install the toolchain
C:\msys64\usr\bin\bash.exe -lc "pacman -S --noconfirm --needed mingw-w64-x86_64-toolchain mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja mingw-w64-x86_64-qt6-base mingw-w64-x86_64-openssl"

# Build
C:\msys64\usr\bin\bash.exe -lc "export PATH=/mingw64/bin:$PATH; cd /d/coding/pmgr/PSMgr/passwdmgr-cpp && cmake -S . -B build-mingw -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build-mingw --parallel"

# Make the exe portable inside build-mingw/ (Qt plugins + all MinGW/OpenSSL DLLs)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\deploy-mingw.ps1
```

The result is `build-mingw\PassVault.exe`. Keep the whole `build-mingw` folder together: `windeployqt` alone does **not** copy the MinGW compiler runtime or Qt's transitive dependencies, so `deploy-mingw.ps1` resolves them automatically and verifies that nothing is missing.

## Run and server setup

- CMake copies `resources/` (including `i18n/*.json` and `english.txt`) next to the exe after every build; keep that folder beside `PassVault.exe` when running or copying the app elsewhere.
- The sync server is fixed in the client to `https://api.psmgr.pp.ua`; there is no in-app server URL setting.
- Deploy `server/` to **Vercel** (its API endpoints are `/api/account` and `/api/records`). Set the `DATABASE_URL` environment variable in Vercel to your Aiven PostgreSQL connection string (`postgres://…`).
- Tables are created automatically on the first API request; `npm run migrate` from `server/` is optional.

## Sync model

- Sync is **per-record last-write-wins** using the entry's `updatedAt` timestamp; deletions are tombstones, so they propagate too.
- A local offline cache lives at `%APPDATA%/PassVault/PassVault/vault.sqlite` (Qt's `AppDataLocation` for organization/app name `PassVault`). It holds ciphertext rows plus the wrapped key — no seed, master key or plaintext.
- Changes sync automatically about every **60 seconds** (and via **Sync now**). While offline, edits are kept locally and pushed on the next successful sync.

## Migrating from the old Python app

There is **no automatic import yet**. The old `.ppmdb` files were encrypted with the password you entered in the Python app and used a different key format, so they cannot be restored from a PassVault seed. Open the old database with `passwdmgr2.py`, copy the entries manually, then create a new PassVault vault and add them there.
