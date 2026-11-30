#include "Bip39.h"

#include "Crypto.h"

#include <QFile>
#include <QList>

namespace {

constexpr int kWordlistSize = 2048;
constexpr int kWordsPerChunk = 11;

QStringList g_wordlist;

bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

int bitAt(const QByteArray &bytes, int index)
{
    if (index < 0 || index >= bytes.size() * 8)
        return 0;
    return (static_cast<unsigned char>(bytes.at(index / 8)) >> (7 - (index % 8))) & 1;
}

void setBit(QByteArray *bytes, int index, int value)
{
    if (index < 0 || index >= bytes->size() * 8)
        return;
    auto &byte = reinterpret_cast<unsigned char &>((*bytes)[index / 8]);
    const unsigned char mask = static_cast<unsigned char>(1 << (7 - (index % 8)));
    if (value)
        byte = static_cast<unsigned char>(byte | mask);
    else
        byte = static_cast<unsigned char>(byte & ~mask);
}

// Rebuilds the entropy bits from word indices and verifies the BIP-39 checksum.
void entropyFromIndices(const QList<int> &indices, int entropyBits,
                        QByteArray *entropy, QByteArray *checksumBits)
{
    const int checksumBitsCount = static_cast<int>(indices.size()) * kWordsPerChunk - entropyBits;
    entropy->fill(char(0), entropyBits / 8);
    checksumBits->fill(char(0), (checksumBitsCount + 7) / 8);

    int absoluteBit = 0;
    for (int index : indices) {
        for (int bit = kWordsPerChunk - 1; bit >= 0; --bit, ++absoluteBit) {
            const int value = (index >> bit) & 1;
            if (absoluteBit < entropyBits)
                setBit(entropy, absoluteBit, value);
            else
                setBit(checksumBits, absoluteBit - entropyBits, value);
        }
    }
}

} // namespace

namespace Bip39 {

bool loadWordlist(const QString &path, QString *error)
{
    if (error)
        error->clear();

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return fail(error, QString("Cannot open wordlist '%1': %2")
                               .arg(path, file.errorString()));
    }

    QByteArray data = file.readAll();
    if (data.startsWith("\xEF\xBB\xBF")) // UTF-8 BOM
        data.remove(0, 3);

    QString text = QString::fromUtf8(data);
    text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    if (text.endsWith(QLatin1Char('\n')))
        text.chop(1);

    const QStringList lines = text.split(QLatin1Char('\n'));
    if (lines.size() != kWordlistSize) {
        return fail(error, QString("Wordlist '%1' must contain %2 words, got %3")
                               .arg(path).arg(kWordlistSize).arg(static_cast<int>(lines.size())));
    }

    QStringList words;
    words.reserve(kWordlistSize);
    for (int i = 0; i < lines.size(); ++i) {
        const QString word = lines.at(i).trimmed();
        if (word.isEmpty()) {
            return fail(error, QString("Empty word at line %1 in '%2'").arg(i + 1).arg(path));
        }
        words.append(word);
    }

    g_wordlist = words;
    return true;
}

bool isWordlistLoaded()
{
    return g_wordlist.size() == kWordlistSize;
}

Generated generate(int wordCount)
{
    Generated result;
    if (wordCount != 12 && wordCount != 24)
        wordCount = 12;
    if (!isWordlistLoaded())
        return result;

    const int entropyBytes = (wordCount / 3) * 4; // 16 or 32 bytes
    const int entropyBits = entropyBytes * 8;

    const QByteArray entropy = Crypto::randomBytes(entropyBytes);
    const QByteArray digest = Crypto::sha256(entropy);
    if (entropy.size() != entropyBytes || digest.isEmpty())
        return result;

    QStringList phrase;
    phrase.reserve(wordCount);
    for (int word = 0; word < wordCount; ++word) {
        int index = 0;
        for (int bit = 0; bit < kWordsPerChunk; ++bit) {
            const int absoluteBit = word * kWordsPerChunk + bit;
            const int value = absoluteBit < entropyBits
                                  ? bitAt(entropy, absoluteBit)
                                  : bitAt(digest, absoluteBit - entropyBits);
            index = (index << 1) | value;
        }
        phrase.append(g_wordlist.at(index));
    }

    result.mnemonic = phrase.join(QLatin1Char(' '));
    result.seed = seedFromMnemonic(result.mnemonic);
    result.masterKey = masterKeyFromSeed(result.seed);
    result.accountId = accountIdFromMasterKey(result.masterKey);
    return result;
}

bool validate(const QString &mnemonic, QString *error)
{
    if (error)
        error->clear();

    if (!isWordlistLoaded())
        return fail(error, QStringLiteral("BIP-39 wordlist is not loaded"));

    const QStringList phrase = words(mnemonic);
    if (phrase.size() != 12 && phrase.size() != 24) {
        return fail(error, QStringLiteral("Mnemonic must contain 12 or 24 words"));
    }

    QList<int> indices;
    indices.reserve(phrase.size());
    for (const QString &word : phrase) {
        const int index = static_cast<int>(g_wordlist.indexOf(word));
        if (index < 0)
            return fail(error, QString("Unknown BIP-39 word: '%1'").arg(word));
        indices.append(index);
    }

    const int totalBits = phrase.size() * kWordsPerChunk;
    const int checksumBitsCount = totalBits / 32;
    const int entropyBits = totalBits - checksumBitsCount;

    QByteArray entropy;
    QByteArray checksumBits;
    entropyFromIndices(indices, entropyBits, &entropy, &checksumBits);

    const QByteArray digest = Crypto::sha256(entropy);
    if (digest.isEmpty())
        return fail(error, QStringLiteral("Cannot compute mnemonic checksum"));

    for (int i = 0; i < checksumBitsCount; ++i) {
        if (bitAt(checksumBits, i) != bitAt(digest, i))
            return fail(error, QStringLiteral("Mnemonic checksum mismatch"));
    }
    return true;
}

QByteArray seedFromMnemonic(const QString &mnemonic, const QString &passphrase)
{
    const QByteArray password = normalize(mnemonic).toUtf8();
    const QByteArray salt = (QStringLiteral("mnemonic") + passphrase).toUtf8();
    return Crypto::pbkdf2Sha512(password, salt, 2048, 64);
}

QByteArray masterKeyFromSeed(const QByteArray &seed)
{
    return Crypto::sha256(QByteArrayLiteral("PassVault-master-key-v1") + seed);
}

QString accountIdFromMasterKey(const QByteArray &masterKey)
{
    return Crypto::toHex(Crypto::hmacSha256(masterKey,
                                            QByteArrayLiteral("PassVault-account-id-v1")));
}

QString normalize(const QString &mnemonic)
{
    return mnemonic.simplified().toLower();
}

QStringList words(const QString &mnemonic)
{
    return normalize(mnemonic).split(QLatin1Char(' '), Qt::SkipEmptyParts);
}

} // namespace Bip39
