# BIP-39 vectors used for manual verification

Entropy (128 bits, all zero):

```
00000000000000000000000000000000
```

Mnemonic (checksum = 4 bits of SHA-256):

```
abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about
```

Seed = `PBKDF2-HMAC-SHA512(mnemonic, "mnemonic" + passphrase, 2048, 64)`:

| Passphrase | Seed (hex) |
|---|---|
| empty | `5eb00bbddcf069084889a8ab9155568165f5c453ccb85e70811aaed6f6da5fc19a5ac40b389cd370d086206dec8aa6c43daea6690f20ad3d8d48b2d2ce9e38e4` |
| `TREZOR` | `c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04` |

PassVault master key = `SHA256("PassVault-master-key-v1" || seed)`:

| Passphrase | Master key (hex) |
|---|---|
| empty | `f5768945650efe7db0a943ae94a15dfea542b8bc27e01b03652fe7505ef0a074` |
| `TREZOR` | `2062d28e9ddcbf23559bb2cd140da3c82bb4ad1adf1d30d6d53fc4e98b46b992` |
