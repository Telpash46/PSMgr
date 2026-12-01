# PSMgr for Android

Native Android client for the PSMgr encrypted password vault. It uses the same
BIP-39 identity derivation, AES-256-GCM record format, optional scrypt-wrapped
cloud key, and `/api/account` + `/api/records` API as the desktop client.

## Features

- Create or restore a vault using a validated 12- or 24-word English recovery phrase.
- Add, edit, delete, search, group, reveal, and copy password entries.
- Generate random passwords and automatically clear copied secrets.
- Store only encrypted records in the local SQLite database.
- Synchronize encrypted records with `https://api.psmgr.pp.ua`; local changes
  remain available offline and are retried on the next sync.
- Optional cloud-password wrapping, device-only PIN unlock backed by Android
  Keystore, light/dark theme, configurable sync and auto-lock intervals.
- Russian, English, Ukrainian, Polish, and Greek interface languages, with
  optional system-language selection and a configurable HTTPS sync endpoint.
- Prevent screenshots and screen recordings while the app is open.

## Build

Open this `android/` directory in Android Studio (AGP 8.7.3, Kotlin 2.0.21,
JDK 17, Android SDK 35), or run `gradle :app:assembleDebug` with a configured
Android SDK. Install the generated APK from `app/build/outputs/apk/debug/`.

The `Android APK` GitHub Actions workflow builds the debug APK on pushes and
pull requests to `android-companion`, and can also be started manually from the
Actions tab. Download the `PSMgr-Android-debug` artifact from the completed run.

The app requires Android 8.0 (API 26) or newer. It does not need a server-side
change; it uses the same API as the desktop app.

If the app crashes, reopen it to see a local diagnostic report. Copy the report
from that screen and review it before sharing; it may contain technical details.

## Security notes

The recovery phrase and master key are never written to the vault database.
Only ciphertext, nonce, timestamps, and tombstones are persisted there. A
configured PIN wraps the master key using a device-bound Android Keystore HMAC
key, so the PIN wrapper cannot be brute-forced from a copied database alone.
Cloud passwords use scrypt with the desktop client's parameters (`N=32768`,
`r=8`, `p=1`) and AES-256-GCM.
