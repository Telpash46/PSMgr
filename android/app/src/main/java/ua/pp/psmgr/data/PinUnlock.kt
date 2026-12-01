package ua.pp.psmgr.data

import android.content.Context
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import android.util.Base64
import javax.crypto.KeyGenerator
import javax.crypto.Mac
import javax.crypto.spec.GCMParameterSpec
import javax.crypto.spec.SecretKeySpec

class PinUnlock(context: Context) {
    private val prefs = context.getSharedPreferences("device_unlock", Context.MODE_PRIVATE)
    private val alias = "psmgr.pin.hmac.v1"

    fun isConfigured(): Boolean = prefs.contains("wrapped_key")

    fun configure(pin: String, masterKey: ByteArray, accountId: String) {
        require(pin.length >= 4 && pin.all(Char::isDigit)) { "PIN must contain at least four digits" }
        val salt = ByteArray(16).also(java.security.SecureRandom()::nextBytes)
        val derived = derive(pin, salt)
        try {
            val nonce = ByteArray(12).also(java.security.SecureRandom()::nextBytes)
            val cipher = javax.crypto.Cipher.getInstance("AES/GCM/NoPadding")
            cipher.init(javax.crypto.Cipher.ENCRYPT_MODE, SecretKeySpec(derived, "AES"), GCMParameterSpec(128, nonce))
            val wrapped = nonce + cipher.doFinal(masterKey)
            prefs.edit()
                .putString("salt", Base64.encodeToString(salt, Base64.NO_WRAP))
                .putString("wrapped_key", Base64.encodeToString(wrapped, Base64.NO_WRAP))
                .putString("account_id", accountId)
                .apply()
        } finally {
            derived.fill(0)
        }
    }

    fun unlock(pin: String, expectedAccountId: String): ByteArray {
        require(prefs.getString("account_id", null) == expectedAccountId) { "PIN is configured for another vault" }
        val salt = Base64.decode(prefs.getString("salt", null) ?: error("PIN unlock is not configured"), Base64.DEFAULT)
        val wrapped = Base64.decode(prefs.getString("wrapped_key", null) ?: error("PIN unlock is not configured"), Base64.DEFAULT)
        require(wrapped.size > 28) { "Stored PIN key is invalid" }
        val derived = derive(pin, salt)
        return try {
            val cipher = javax.crypto.Cipher.getInstance("AES/GCM/NoPadding")
            cipher.init(javax.crypto.Cipher.DECRYPT_MODE, SecretKeySpec(derived, "AES"),
                GCMParameterSpec(128, wrapped.copyOfRange(0, 12)))
            cipher.doFinal(wrapped.copyOfRange(12, wrapped.size))
        } finally {
            derived.fill(0)
        }
    }

    fun clear() {
        prefs.edit().clear().apply()
        val keyStore = java.security.KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        if (keyStore.containsAlias(alias)) keyStore.deleteEntry(alias)
    }

    private fun derive(pin: String, salt: ByteArray): ByteArray {
        val keyStore = java.security.KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        val key = if (keyStore.containsAlias(alias)) {
            keyStore.getKey(alias, null)
        } else {
            val generator = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_HMAC_SHA256, "AndroidKeyStore")
            generator.init(KeyGenParameterSpec.Builder(alias, KeyProperties.PURPOSE_SIGN)
                .setDigests(KeyProperties.DIGEST_SHA256).build())
            generator.generateKey()
        }
        return Mac.getInstance("HmacSHA256").run {
            init(key)
            update(salt)
            doFinal(pin.toByteArray(Charsets.UTF_8))
        }
    }
}
