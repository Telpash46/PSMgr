# Security model

## Keys

| Value | Where it exists | Notes |
|---|---|---|
| BIP-39 seed (64 bytes) | RAM only, during unlock | Derived from the 12 words with PBKDF2-HMAC-SHA512, 2048 iterations. Never stored or sent. |
| Master key (32 bytes) | RAM only | `SHA256("PassVault-master-key-v1" || seed)`. Encrypts every record with AES-256-GCM. |
| Account ID | Local SQLite + server | Hex of `HMAC-SHA256(masterKey, "PassVault-account-id-v1")`. Used as a bearer capability; treat it like a password. HTTPS only. |
| Wrapped key | Local SQLite + server | Master key encrypted with a key derived from the optional cloud password. Server cannot decrypt it. |
| Cloud verifier | Local SQLite + server | `SHA256(scrypt(password, salt, 2^15, 8, 1, 32))`. Server checks it before releasing the wrapped key. |

## What the server sees

- Account ID (capability token)
- Wrapped master key (ciphertext)
- Password verifier (one-way hash)
- Per-record ciphertext + nonce + timestamp + deleted flag

It never receives the seed, the master key, service names, logins, passwords, or notes.

## Cloud password

It is **optional**. When enabled, restoring on a new device requires both the 12 words and the cloud password. There is no password reset: losing either one loses access. This is intentional — the same trade-off as a hardware wallet passphrase.

When disabled, the server has no verifier and hands the wrapped key to anyone who knows the account ID. The account ID is derived from the seed, so knowing the seed is still required.

## Sync

Per-record last-write-wins, keyed by a client-generated millisecond timestamp. Deleted entries are kept as tombstones so they do not reappear from another device. The client keeps an offline SQLite cache and pushes only dirty rows.

## Known limitations

- The client timestamp comes from the local clock; a badly skewed clock can lose a conflicting edit.
- Rate limiting and account enumeration protection are not implemented in the reference server. Add them before production use.
- No automatic import from the old Python/`.ppmdb` format yet.
