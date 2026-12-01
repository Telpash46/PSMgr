package ua.pp.psmgr.data

import android.content.Context
import android.os.Build
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import android.util.Base64
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

class BiometricUnlock(context: Context) {
    private val prefs = context.getSharedPreferences("device_biometric", Context.MODE_PRIVATE)
    private val alias = "psmgr.biometric.aes.v1"

    fun isConfigured(): Boolean = prefs.contains("wrapped_key")

    fun encryptionCipher(): Cipher = Cipher.getInstance("AES/GCM/NoPadding").apply {
        init(Cipher.ENCRYPT_MODE, getOrCreateKey())
    }

    fun decryptionCipher(): Cipher {
        val wrapped = Base64.decode(prefs.getString("wrapped_key", null) ?: error("Biometric unlock is not configured"), Base64.DEFAULT)
        require(wrapped.size > 28) { "Stored biometric key is invalid" }
        return Cipher.getInstance("AES/GCM/NoPadding").apply {
            init(Cipher.DECRYPT_MODE, getOrCreateKey(), GCMParameterSpec(128, wrapped.copyOfRange(0, 12)))
        }
    }

    fun store(cipher: Cipher, masterKey: ByteArray, accountId: String) {
        val wrapped = cipher.iv + cipher.doFinal(masterKey)
        prefs.edit()
            .putString("wrapped_key", Base64.encodeToString(wrapped, Base64.NO_WRAP))
            .putString("account_id", accountId)
            .apply()
    }

    fun unwrap(cipher: Cipher, expectedAccountId: String): ByteArray {
        require(prefs.getString("account_id", null) == expectedAccountId) { "Biometrics are configured for another vault" }
        val wrapped = Base64.decode(prefs.getString("wrapped_key", null) ?: error("Biometric unlock is not configured"), Base64.DEFAULT)
        return cipher.doFinal(wrapped.copyOfRange(12, wrapped.size))
    }

    fun clear() {
        prefs.edit().clear().apply()
        val keyStore = java.security.KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        if (keyStore.containsAlias(alias)) keyStore.deleteEntry(alias)
    }

    private fun getOrCreateKey(): SecretKey {
        val keyStore = java.security.KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        if (keyStore.containsAlias(alias)) return keyStore.getKey(alias, null) as SecretKey

        val generator = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore")
        val spec = KeyGenParameterSpec.Builder(
            alias,
            KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT,
        )
            .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
            .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
            .setUserAuthenticationRequired(true)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            spec.setUserAuthenticationParameters(0, KeyProperties.AUTH_BIOMETRIC_STRONG)
        } else {
            spec.setUserAuthenticationValidityDurationSeconds(-1)
        }
        generator.init(spec.build())
        return generator.generateKey()
    }
}
