package ua.pp.psmgr.data

import android.content.Context
import org.bouncycastle.crypto.generators.SCrypt
import org.json.JSONObject
import java.security.MessageDigest
import java.security.SecureRandom
import java.util.Locale
import javax.crypto.Cipher
import javax.crypto.Mac
import javax.crypto.SecretKeyFactory
import javax.crypto.spec.GCMParameterSpec
import javax.crypto.spec.PBEKeySpec
import javax.crypto.spec.SecretKeySpec

class VaultCrypto(context: Context) {
    private val words = context.assets.open("english.txt").bufferedReader().useLines { lines ->
        lines.map(String::trim).filter(String::isNotEmpty).toList()
    }

    init {
        require(words.size == 2048) { "BIP-39 English wordlist must contain 2048 words" }
    }

    data class Identity(val mnemonic: String, val masterKey: ByteArray, val accountId: String)
    data class Encrypted(val nonce: ByteArray, val ciphertext: ByteArray)

    fun generateMnemonic(): String {
        val entropy = ByteArray(16).also(SecureRandom()::nextBytes)
        val checksum = sha256(entropy)
        val bits = entropy + checksum.copyOfRange(0, 1)
        return (0 until 12).joinToString(" ") { word ->
            var index = 0
            repeat(11) { bit ->
                val absolute = word * 11 + bit
                index = (index shl 1) or ((bits[absolute / 8].toInt() ushr (7 - absolute % 8)) and 1)
            }
            words[index]
        }
    }

    fun identityFromMnemonic(mnemonic: String): Identity {
        val normalized = normalize(mnemonic)
        val phrase = normalized.split(" ").filter(String::isNotEmpty)
        require(phrase.size == 12 || phrase.size == 24) { "Mnemonic must contain 12 or 24 words" }
        val indices = phrase.map { words.indexOf(it).also { index -> require(index >= 0) { "Unknown recovery word" } } }
        val totalBits = indices.size * 11
        val entropyBits = totalBits * 32 / 33
        val entropy = ByteArray(entropyBits / 8)
        indices.forEachIndexed { wordIndex, index ->
            repeat(11) { bit ->
                val absolute = wordIndex * 11 + bit
                if (absolute < entropyBits && ((index ushr (10 - bit)) and 1) == 1) {
                    val b = absolute / 8
                    entropy[b] = (entropy[b].toInt() or (1 shl (7 - absolute % 8))).toByte()
                }
            }
        }
        val checksum = sha256(entropy)
        for (absolute in entropyBits until totalBits) {
            val index = indices[absolute / 11]
            val actual = (index ushr (10 - absolute % 11)) and 1
            val checksumBit = absolute - entropyBits
            val expected = (checksum[checksumBit / 8].toInt() ushr (7 - checksumBit % 8)) and 1
            require(actual == expected) { "Recovery phrase checksum is invalid" }
        }
        val seed = pbkdf2(normalized.toByteArray(Charsets.UTF_8), "mnemonic".toByteArray(), 2048, 64)
        val masterKey = sha256("PassVault-master-key-v1".toByteArray() + seed)
        seed.fill(0)
        val accountId = hmac(masterKey, "PassVault-account-id-v1".toByteArray()).toHex()
        return Identity(normalized, masterKey, accountId)
    }

    fun encrypt(key: ByteArray, plaintext: ByteArray): Encrypted {
        require(key.size == 32)
        val nonce = ByteArray(12).also(SecureRandom()::nextBytes)
        val cipher = Cipher.getInstance("AES/GCM/NoPadding")
        cipher.init(Cipher.ENCRYPT_MODE, SecretKeySpec(key, "AES"), GCMParameterSpec(128, nonce))
        return Encrypted(nonce, cipher.doFinal(plaintext))
    }

    fun decrypt(key: ByteArray, nonce: ByteArray, ciphertext: ByteArray): ByteArray {
        require(key.size == 32 && nonce.size == 12)
        val cipher = Cipher.getInstance("AES/GCM/NoPadding")
        cipher.init(Cipher.DECRYPT_MODE, SecretKeySpec(key, "AES"), GCMParameterSpec(128, nonce))
        return cipher.doFinal(ciphertext)
    }

    fun scrypt(password: String, salt: ByteArray): ByteArray {
        val passwordBytes = password.toByteArray(Charsets.UTF_8)
        return try {
            SCrypt.generate(passwordBytes, salt, 1 shl 15, 8, 1, 32)
        } finally {
            passwordBytes.fill(0)
        }
    }

    fun sha256(bytes: ByteArray): ByteArray = MessageDigest.getInstance("SHA-256").digest(bytes)

    fun hmac(key: ByteArray, data: ByteArray): ByteArray {
        val mac = Mac.getInstance("HmacSHA256")
        mac.init(SecretKeySpec(key, "HmacSHA256"))
        return mac.doFinal(data)
    }

    fun entryJson(entry: VaultEntry): ByteArray = JSONObject()
        .put("id", entry.id)
        .put("service", entry.service)
        .put("login", entry.login)
        .put("password", entry.password)
        .put("note", entry.note)
        .put("group", entry.group)
        .put("updatedAt", entry.updatedAt)
        .put("deleted", entry.deleted)
        .toString().toByteArray(Charsets.UTF_8)

    fun parseEntry(bytes: ByteArray, record: ServerRecord): VaultEntry {
        val json = JSONObject(bytes.toString(Charsets.UTF_8))
        return VaultEntry(
            id = json.optString("id", record.id),
            service = json.optString("service"),
            login = json.optString("login"),
            password = json.optString("password"),
            note = json.optString("note"),
            group = json.optString("group").trim(),
            updatedAt = json.optLong("updatedAt", record.updatedAt),
            deleted = json.optBoolean("deleted", record.deleted),
        )
    }

    fun deriveCloudMeta(accountId: String, masterKey: ByteArray, password: String): AccountMeta {
        val salt = ByteArray(16).also(SecureRandom()::nextBytes)
        val derived = scrypt(password, salt)
        try {
            val wrapped = encrypt(derived, masterKey)
            val verifier = sha256(derived).toHex()
            return AccountMeta(accountId, wrapped.nonce + wrapped.ciphertext, salt, verifier, System.currentTimeMillis())
        } finally {
            derived.fill(0)
        }
    }

    fun cloudKey(password: String, salt: ByteArray): ByteArray = scrypt(password, salt)

    fun randomPassword(length: Int, symbols: Boolean, numbers: Boolean): String {
        val alphabet = buildString {
            append("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")
            if (numbers) append("0123456789")
            if (symbols) append("!@#$%^&*()-_=+[]{};:,.?")
        }
        val random = SecureRandom()
        return buildString(length) { repeat(length) { append(alphabet[random.nextInt(alphabet.length)]) } }
    }

    fun uuid(): String {
        val bytes = ByteArray(16).also(SecureRandom()::nextBytes)
        bytes[6] = ((bytes[6].toInt() and 0x0f) or 0x40).toByte()
        bytes[8] = ((bytes[8].toInt() and 0x3f) or 0x80).toByte()
        val hex = bytes.toHex()
        return "${hex.substring(0, 8)}-${hex.substring(8, 12)}-${hex.substring(12, 16)}-${hex.substring(16, 20)}-${hex.substring(20)}"
    }

    private fun pbkdf2(password: ByteArray, salt: ByteArray, rounds: Int, length: Int): ByteArray {
        val chars = password.toString(Charsets.UTF_8).toCharArray()
        val spec = PBEKeySpec(chars, salt, rounds, length * 8)
        return try {
            SecretKeyFactory.getInstance("PBKDF2WithHmacSHA512").generateSecret(spec).encoded
        } finally {
            spec.clearPassword()
            chars.fill('\u0000')
        }
    }

    private fun normalize(value: String): String = value.trim().lowercase(Locale.ROOT).split(Regex("\\s+")).joinToString(" ")

    private fun ByteArray.toHex(): String = joinToString("") { "%02x".format(it.toInt() and 0xff) }
}
