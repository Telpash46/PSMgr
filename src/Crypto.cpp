#include "Crypto.h"

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/kdf.h>
#include <openssl/rand.h>

#include <QtGlobal>

#include <cstdint>
#include <memory>

namespace {

constexpr int kTagSize = 16;
constexpr int kNonceSize = 12;

using CipherContext = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;

} // namespace

namespace Crypto {

QByteArray randomBytes(int length)
{
    if (length <= 0)
        return QByteArray();

    QByteArray bytes(length, Qt::Uninitialized);
    if (RAND_bytes(reinterpret_cast<unsigned char *>(bytes.data()), length) != 1)
        return QByteArray();
    return bytes;
}

QByteArray sha256(const QByteArray &data)
{
    QByteArray digest(EVP_MAX_MD_SIZE, Qt::Uninitialized);
    unsigned int length = 0;
    if (EVP_Digest(data.constData(), static_cast<size_t>(data.size()),
                   reinterpret_cast<unsigned char *>(digest.data()), &length,
                   EVP_sha256(), nullptr) != 1) {
        return QByteArray();
    }
    digest.resize(static_cast<int>(length));
    return digest;
}

QByteArray hmacSha256(const QByteArray &key, const QByteArray &data)
{
    QByteArray digest(EVP_MAX_MD_SIZE, Qt::Uninitialized);
    unsigned int length = 0;
    if (HMAC(EVP_sha256(), key.constData(), static_cast<int>(key.size()),
             reinterpret_cast<const unsigned char *>(data.constData()),
             static_cast<size_t>(data.size()),
             reinterpret_cast<unsigned char *>(digest.data()), &length) == nullptr) {
        return QByteArray();
    }
    digest.resize(static_cast<int>(length));
    return digest;
}

QByteArray pbkdf2Sha512(const QByteArray &password, const QByteArray &salt,
                        int iterations, int dkLen)
{
    if (iterations <= 0 || dkLen <= 0)
        return QByteArray();

    QByteArray key(dkLen, Qt::Uninitialized);
    if (PKCS5_PBKDF2_HMAC(password.constData(), static_cast<int>(password.size()),
                          reinterpret_cast<const unsigned char *>(salt.constData()),
                          static_cast<int>(salt.size()), iterations, EVP_sha512(), dkLen,
                          reinterpret_cast<unsigned char *>(key.data())) != 1) {
        return QByteArray();
    }
    return key;
}

QByteArray scrypt(const QByteArray &password, const QByteArray &salt,
                  int n, int r, int p, int dkLen)
{
    if (n <= 1 || r <= 0 || p <= 0 || dkLen <= 0)
        return QByteArray();

    const uint64_t nn = static_cast<uint64_t>(n);
    const uint64_t rr = static_cast<uint64_t>(r);
    const uint64_t pp = static_cast<uint64_t>(p);
    // OpenSSL's built-in default limit is 32 MiB, which is just below what
    // N = 2^15 / r = 8 needs.  Allow for V + B plus a little headroom.
    if (nn > (UINT64_MAX / 128 - pp) / rr)
        return QByteArray();
    uint64_t maxmem = 128 * rr * (nn + pp) + 1024 * 1024;
    maxmem = qMax(maxmem, uint64_t(64) * 1024 * 1024);

    QByteArray key(dkLen, Qt::Uninitialized);
    if (EVP_PBE_scrypt(password.constData(), static_cast<size_t>(password.size()),
                       reinterpret_cast<const unsigned char *>(salt.constData()),
                       static_cast<size_t>(salt.size()),
                       nn, rr, pp, maxmem,
                       reinterpret_cast<unsigned char *>(key.data()),
                       static_cast<size_t>(dkLen)) != 1) {
        return QByteArray();
    }
    return key;
}

QByteArray aesGcmEncrypt(const QByteArray &key, const QByteArray &plaintext,
                         QByteArray *nonceOut)
{
    if (key.size() != 32)
        return QByteArray();

    const QByteArray nonce = randomBytes(kNonceSize);
    if (nonce.size() != kNonceSize)
        return QByteArray();

    CipherContext ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx)
        return QByteArray();

    int ok = EVP_EncryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr);
    ok = ok && EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_AEAD_SET_IVLEN, kNonceSize, nullptr);
    ok = ok && EVP_EncryptInit_ex(ctx.get(), nullptr, nullptr,
                                  reinterpret_cast<const unsigned char *>(key.constData()),
                                  reinterpret_cast<const unsigned char *>(nonce.constData()));

    QByteArray buffer(plaintext.size() + EVP_MAX_BLOCK_LENGTH, Qt::Uninitialized);
    int written = 0;
    int total = 0;
    if (ok) {
        ok = EVP_EncryptUpdate(ctx.get(),
                               reinterpret_cast<unsigned char *>(buffer.data()), &written,
                               reinterpret_cast<const unsigned char *>(plaintext.constData()),
                               static_cast<int>(plaintext.size()));
        total = written;
    }
    if (ok) {
        ok = EVP_EncryptFinal_ex(ctx.get(),
                                 reinterpret_cast<unsigned char *>(buffer.data()) + total,
                                 &written);
        total += written;
    }

    unsigned char tag[kTagSize];
    if (ok && EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_AEAD_GET_TAG, kTagSize, tag) == 1) {
        buffer.resize(total);
        QByteArray result;
        result.reserve(kNonceSize + buffer.size() + kTagSize);
        result.append(nonce);
        result.append(buffer);
        result.append(reinterpret_cast<const char *>(tag), kTagSize);
        if (nonceOut)
            *nonceOut = nonce;
        return result;
    }
    return QByteArray();
}

bool aesGcmDecrypt(const QByteArray &key, const QByteArray &nonce,
                   const QByteArray &ciphertextAndTag, QByteArray *plaintextOut)
{
    if (key.size() != 32 || nonce.size() != kNonceSize ||
        ciphertextAndTag.size() < kTagSize) {
        return false;
    }

    const int ciphertextSize = ciphertextAndTag.size() - kTagSize;
    // EVP_CIPHER_CTX_ctrl takes a non-const tag pointer.
    QByteArray tag = ciphertextAndTag.right(kTagSize);

    CipherContext ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
    if (!ctx)
        return false;

    int ok = EVP_DecryptInit_ex(ctx.get(), EVP_aes_256_gcm(), nullptr, nullptr, nullptr);
    ok = ok && EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_AEAD_SET_IVLEN, kNonceSize, nullptr);
    ok = ok && EVP_DecryptInit_ex(ctx.get(), nullptr, nullptr,
                                  reinterpret_cast<const unsigned char *>(key.constData()),
                                  reinterpret_cast<const unsigned char *>(nonce.constData()));

    QByteArray buffer(ciphertextSize + EVP_MAX_BLOCK_LENGTH, Qt::Uninitialized);
    int written = 0;
    int total = 0;
    if (ok) {
        ok = EVP_DecryptUpdate(ctx.get(),
                               reinterpret_cast<unsigned char *>(buffer.data()), &written,
                               reinterpret_cast<const unsigned char *>(ciphertextAndTag.constData()),
                               ciphertextSize);
        total = written;
    }
    if (ok) {
        ok = EVP_CIPHER_CTX_ctrl(ctx.get(), EVP_CTRL_AEAD_SET_TAG, kTagSize, tag.data());
    }
    if (ok) {
        ok = EVP_DecryptFinal_ex(ctx.get(),
                                 reinterpret_cast<unsigned char *>(buffer.data()) + total,
                                 &written);
    }
    if (!ok)
        return false;

    buffer.resize(total);
    if (plaintextOut)
        *plaintextOut = buffer;
    return true;
}

QString toHex(const QByteArray &data)
{
    return QString::fromLatin1(data.toHex());
}

QByteArray fromHex(const QString &hex)
{
    return QByteArray::fromHex(hex.toLatin1());
}

QString toBase64(const QByteArray &data)
{
    return QString::fromLatin1(data.toBase64());
}

QByteArray fromBase64(const QString &b64)
{
    return QByteArray::fromBase64(b64.toLatin1());
}

QString uuid()
{
    QByteArray bytes = randomBytes(16);
    if (bytes.size() != 16)
        return QString();

    auto *raw = reinterpret_cast<unsigned char *>(bytes.data());
    raw[6] = static_cast<unsigned char>((raw[6] & 0x0f) | 0x40); // version 4
    raw[8] = static_cast<unsigned char>((raw[8] & 0x3f) | 0x80); // variant 10xx

    const QString hex = QString::fromLatin1(bytes.toHex());
    return hex.mid(0, 8) + QLatin1Char('-') + hex.mid(8, 4) + QLatin1Char('-') +
           hex.mid(12, 4) + QLatin1Char('-') + hex.mid(16, 4) + QLatin1Char('-') +
           hex.mid(20);
}

bool constantTimeEquals(const QString &a, const QString &b)
{
    if (a.size() != b.size())
        return false;

    const QByteArray first = QByteArray::fromHex(a.toLatin1());
    const QByteArray second = QByteArray::fromHex(b.toLatin1());
    if (first.size() != second.size())
        return false;

    volatile unsigned int difference = 0;
    const auto *left = reinterpret_cast<const unsigned char *>(first.constData());
    const auto *right = reinterpret_cast<const unsigned char *>(second.constData());
    for (int i = 0; i < first.size(); ++i)
        difference |= static_cast<unsigned int>(left[i] ^ right[i]);

    return difference == 0;
}

} // namespace Crypto
