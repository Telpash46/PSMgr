#pragma once

#include <QByteArray>
#include <QString>

namespace Crypto {

QByteArray randomBytes(int length);
QByteArray sha256(const QByteArray &data);
QByteArray hmacSha256(const QByteArray &key, const QByteArray &data);

// BIP-39 seed derivation uses PBKDF2-HMAC-SHA512 with 2048 iterations.
QByteArray pbkdf2Sha512(const QByteArray &password,
                        const QByteArray &salt,
                        int iterations,
                        int dkLen);

// Used for the optional cloud password key wrapping.
QByteArray scrypt(const QByteArray &password,
                  const QByteArray &salt,
                  int n, int r, int p,
                  int dkLen);

// AES-256-GCM. `key` must be 32 bytes.
// Encrypt returns nonce(12) || ciphertext || tag(16).
QByteArray aesGcmEncrypt(const QByteArray &key,
                         const QByteArray &plaintext,
                         QByteArray *nonceOut = nullptr);
bool aesGcmDecrypt(const QByteArray &key,
                   const QByteArray &nonce,
                   const QByteArray &ciphertextAndTag,
                   QByteArray *plaintextOut);

QString toHex(const QByteArray &data);
QByteArray fromHex(const QString &hex);
QString toBase64(const QByteArray &data);
QByteArray fromBase64(const QString &b64);

QString uuid();

// Constant-time comparison for hex verifiers of equal length.
bool constantTimeEquals(const QString &a, const QString &b);

} // namespace Crypto
