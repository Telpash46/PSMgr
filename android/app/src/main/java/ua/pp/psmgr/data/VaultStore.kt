package ua.pp.psmgr.data

import android.content.ContentValues
import android.content.Context
import android.database.sqlite.SQLiteDatabase
import android.database.sqlite.SQLiteOpenHelper
import android.util.Base64

class VaultStore(context: Context) : SQLiteOpenHelper(context, "vault.sqlite", null, 1) {
    override fun onCreate(db: SQLiteDatabase) {
        db.execSQL("CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT NOT NULL)")
        db.execSQL(
            "CREATE TABLE records (id TEXT PRIMARY KEY, ciphertext BLOB NOT NULL, nonce BLOB NOT NULL, " +
                "updated_at INTEGER NOT NULL, deleted INTEGER NOT NULL, dirty INTEGER NOT NULL)"
        )
    }

    override fun onUpgrade(db: SQLiteDatabase, oldVersion: Int, newVersion: Int) = Unit

    @Synchronized
    fun saveAccount(meta: AccountMeta, pendingUpload: Boolean = false) {
        writableDatabase.beginTransaction()
        try {
            putMeta("accountId", meta.accountId)
            putMeta("wrappedKey", Base64.encodeToString(meta.wrappedKey, Base64.NO_WRAP))
            putMeta("wrapSalt", Base64.encodeToString(meta.wrapSalt, Base64.NO_WRAP))
            putMeta("verifier", meta.verifier)
            putMeta("updatedAt", meta.updatedAt.toString())
            putMeta("accountDirty", pendingUpload.toString())
            writableDatabase.setTransactionSuccessful()
        } finally {
            writableDatabase.endTransaction()
        }
    }

    @Synchronized
    fun switchAccount(accountId: String) {
        val current = loadAccount()?.accountId
        check(current == null || current == accountId) {
            "A different vault is already stored on this device. Log out before switching accounts."
        }
    }

    @Synchronized
    fun loadAccount(): AccountMeta? {
        val id = getMeta("accountId") ?: return null
        return AccountMeta(
            accountId = id,
            wrappedKey = decodeMeta("wrappedKey"),
            wrapSalt = decodeMeta("wrapSalt"),
            verifier = getMeta("verifier").orEmpty(),
            updatedAt = getMeta("updatedAt")?.toLongOrNull() ?: 0,
        )
    }

    @Synchronized
    fun clearVault() {
        writableDatabase.beginTransaction()
        try {
            writableDatabase.delete("records", null, null)
            writableDatabase.delete("meta", null, null)
            writableDatabase.setTransactionSuccessful()
        } finally {
            writableDatabase.endTransaction()
        }
    }

    @Synchronized
    fun saveLocal(record: ServerRecord) {
        writeRecord(record.copy(dirty = true))
    }

    @Synchronized
    fun records(): List<ServerRecord> = readRecords("SELECT * FROM records ORDER BY updated_at", null)

    @Synchronized
    fun dirtyRecords(): List<ServerRecord> = readRecords("SELECT * FROM records WHERE dirty = 1 ORDER BY updated_at", null)

    @Synchronized
    fun markSynced(id: String) {
        writableDatabase.update("records", ContentValues().apply { put("dirty", 0) }, "id = ?", arrayOf(id))
    }

    @Synchronized
    fun applyRemote(record: ServerRecord) {
        val current = readRecords("SELECT * FROM records WHERE id = ?", arrayOf(record.id)).firstOrNull()
        if (current == null || current.updatedAt < record.updatedAt) {
            writeRecord(record.copy(dirty = false))
        }
    }

    @Synchronized
    fun lastSync(): Long = getMeta("lastSync")?.toLongOrNull() ?: 0

    @Synchronized
    fun setLastSync(timestamp: Long) = putMeta("lastSync", timestamp.toString())

    @Synchronized
    fun accountNeedsUpload(): Boolean = getMeta("accountDirty") == "true"

    @Synchronized
    fun markAccountUploaded() = putMeta("accountDirty", "false")

    private fun writeRecord(record: ServerRecord) {
        val values = ContentValues().apply {
            put("id", record.id)
            put("ciphertext", record.ciphertext)
            put("nonce", record.nonce)
            put("updated_at", record.updatedAt)
            put("deleted", if (record.deleted) 1 else 0)
            put("dirty", if (record.dirty) 1 else 0)
        }
        writableDatabase.insertWithOnConflict("records", null, values, SQLiteDatabase.CONFLICT_REPLACE)
    }

    private fun readRecords(sql: String, args: Array<String>?): List<ServerRecord> {
        val result = mutableListOf<ServerRecord>()
        readableDatabase.rawQuery(sql, args).use { cursor ->
            while (cursor.moveToNext()) {
                result += ServerRecord(
                    id = cursor.getString(cursor.getColumnIndexOrThrow("id")),
                    ciphertext = cursor.getBlob(cursor.getColumnIndexOrThrow("ciphertext")),
                    nonce = cursor.getBlob(cursor.getColumnIndexOrThrow("nonce")),
                    updatedAt = cursor.getLong(cursor.getColumnIndexOrThrow("updated_at")),
                    deleted = cursor.getInt(cursor.getColumnIndexOrThrow("deleted")) != 0,
                    dirty = cursor.getInt(cursor.getColumnIndexOrThrow("dirty")) != 0,
                )
            }
        }
        return result
    }

    private fun putMeta(key: String, value: String) {
        writableDatabase.insertWithOnConflict(
            "meta", null, ContentValues().apply { put("key", key); put("value", value) },
            SQLiteDatabase.CONFLICT_REPLACE,
        )
    }

    private fun getMeta(key: String): String? =
        readableDatabase.rawQuery("SELECT value FROM meta WHERE key = ?", arrayOf(key)).use { cursor ->
            if (cursor.moveToFirst()) cursor.getString(0) else null
        }

    private fun decodeMeta(key: String): ByteArray =
        Base64.decode(getMeta(key).orEmpty(), Base64.DEFAULT)
}
