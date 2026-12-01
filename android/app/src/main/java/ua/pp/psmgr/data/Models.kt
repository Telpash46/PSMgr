package ua.pp.psmgr.data

data class VaultEntry(
    val id: String,
    val service: String,
    val login: String,
    val password: String,
    val note: String,
    val group: String,
    val updatedAt: Long,
    val deleted: Boolean = false,
)

data class AccountMeta(
    val accountId: String,
    val wrappedKey: ByteArray = byteArrayOf(),
    val wrapSalt: ByteArray = byteArrayOf(),
    val verifier: String = "",
    val updatedAt: Long = 0,
)

data class ServerRecord(
    val id: String,
    val ciphertext: ByteArray,
    val nonce: ByteArray,
    val updatedAt: Long,
    val deleted: Boolean,
    val dirty: Boolean = false,
)
