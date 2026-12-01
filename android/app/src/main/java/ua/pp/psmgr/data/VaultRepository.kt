package ua.pp.psmgr.data

import android.content.Context
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext

class VaultRepository(context: Context) {
    val crypto = VaultCrypto(context)
    val store = VaultStore(context)
    private val preferences = context.getSharedPreferences("settings", Context.MODE_PRIVATE)
    private val api = SyncApi(preferences.getString("server_url", null) ?: "https://api.psmgr.pp.ua")

    val serverUrl: String
        get() = api.baseUrl

    fun setServerUrl(url: String) {
        api.baseUrl = url
        preferences.edit().putString("server_url", api.baseUrl).apply()
    }

    data class RecoveryLookup(val meta: AccountMeta, val found: Boolean, val hasCloudPassword: Boolean)

    suspend fun lookupRecovery(accountId: String): RecoveryLookup = withContext(Dispatchers.IO) {
        val remote = api.getAccount(accountId)
        if (!remote.hasCloudPassword) {
            store.switchAccount(accountId)
            if (remote.found) store.saveAccount(remote.meta)
        }
        RecoveryLookup(remote.meta, remote.found, remote.hasCloudPassword)
    }

    suspend fun createCloudMeta(accountId: String, masterKey: ByteArray, password: String?): AccountMeta =
        withContext(Dispatchers.IO) {
            val meta = if (password.isNullOrEmpty()) {
                AccountMeta(accountId, updatedAt = System.currentTimeMillis())
            } else {
                crypto.deriveCloudMeta(accountId, masterKey, password)
            }
            store.switchAccount(accountId)
            store.saveAccount(meta, pendingUpload = true)
            api.putAccount(meta)
            store.markAccountUploaded()
            meta
        }

    suspend fun unlockCloud(
        accountId: String,
        masterKey: ByteArray,
        meta: AccountMeta,
        password: String,
    ): AccountMeta = withContext(Dispatchers.IO) {
        val derived = crypto.cloudKey(password, meta.wrapSalt)
        val verifier = crypto.sha256(derived).joinToString("") { "%02x".format(it.toInt() and 0xff) }
        val remote = api.getAccount(accountId, verifier)
        require(remote.meta.wrappedKey.size > 28) { "Incorrect cloud password or invalid wrapped key" }
        val unwrapped = try {
            crypto.decrypt(derived, remote.meta.wrappedKey.copyOfRange(0, 12),
                remote.meta.wrappedKey.copyOfRange(12, remote.meta.wrappedKey.size))
        } finally {
            derived.fill(0)
        }
        val keyMatches = unwrapped.contentEquals(masterKey)
        unwrapped.fill(0)
        require(keyMatches) { "Recovery phrase and cloud account do not match" }
        store.switchAccount(accountId)
        store.saveAccount(remote.meta.copy(verifier = verifier))
        remote.meta.copy(verifier = verifier)
    }

    suspend fun persistLocalAccount(accountId: String) = withContext(Dispatchers.IO) {
        val existing = store.loadAccount()
        store.switchAccount(accountId)
        if (existing == null || existing.accountId != accountId) store.saveAccount(AccountMeta(accountId))
    }

    suspend fun entries(masterKey: ByteArray): List<VaultEntry> = withContext(Dispatchers.IO) {
        store.records().asSequence().filterNot(ServerRecord::deleted).mapNotNull { record ->
            runCatching { crypto.parseEntry(crypto.decrypt(masterKey, record.nonce, record.ciphertext), record) }.getOrNull()
        }.filterNot(VaultEntry::deleted).toList()
    }

    suspend fun saveEntry(masterKey: ByteArray, entry: VaultEntry) = withContext(Dispatchers.IO) {
        val encrypted = crypto.encrypt(masterKey, crypto.entryJson(entry))
        store.saveLocal(ServerRecord(entry.id, encrypted.ciphertext, encrypted.nonce, entry.updatedAt, entry.deleted, true))
    }

    suspend fun sync(accountId: String, masterKey: ByteArray): List<VaultEntry> = withContext(Dispatchers.IO) {
        if (store.accountNeedsUpload()) {
            val meta = store.loadAccount() ?: error("No local account metadata")
            api.putAccount(meta)
            store.markAccountUploaded()
        }
        val dirty = store.dirtyRecords()
        if (dirty.isNotEmpty()) {
            api.postRecords(accountId, dirty)
            dirty.forEach { store.markSynced(it.id) }
        }
        val remote = api.getRecords(accountId, store.lastSync())
        remote.records.forEach(store::applyRemote)
        store.setLastSync(remote.serverTime)
        store.records().asSequence().filterNot(ServerRecord::deleted).mapNotNull { record ->
            runCatching { crypto.parseEntry(crypto.decrypt(masterKey, record.nonce, record.ciphertext), record) }.getOrNull()
        }.filterNot(VaultEntry::deleted).toList()
    }

    suspend fun logout() = withContext(Dispatchers.IO) { store.clearVault() }
}
