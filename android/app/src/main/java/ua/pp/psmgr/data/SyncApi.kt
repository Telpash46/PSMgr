package ua.pp.psmgr.data

import android.util.Base64
import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URI
import java.net.URL

class SyncApi(baseUrl: String = "https://api.psmgr.pp.ua") {
    @Volatile
    var baseUrl: String = normalizeBaseUrl(baseUrl)
        set(value) {
            field = normalizeBaseUrl(value)
        }

    data class RemoteAccount(val meta: AccountMeta, val found: Boolean, val hasCloudPassword: Boolean)
    data class RemoteRecords(val records: List<ServerRecord>, val serverTime: Long)

    fun getAccount(id: String, verifier: String = ""): RemoteAccount {
        val encoded = java.net.URLEncoder.encode(id, Charsets.UTF_8.name())
        val json = request("GET", "/api/account?id=$encoded", null, verifier = verifier)
        val found = json.optBoolean("found", true)
        val meta = if (!found) AccountMeta(id) else AccountMeta(
            accountId = id,
            wrappedKey = json.optString("wrappedKey").decodeBase64(),
            wrapSalt = json.optString("wrapSalt").decodeBase64(),
            updatedAt = json.optLong("updatedAt"),
        )
        return RemoteAccount(meta, found, json.optBoolean("hasCloudPassword"))
    }

    fun putAccount(meta: AccountMeta) {
        request("PUT", "/api/account", JSONObject()
            .put("accountId", meta.accountId)
            .put("wrappedKey", meta.wrappedKey.toBase64())
            .put("wrapSalt", meta.wrapSalt.toBase64())
            .put("verifier", meta.verifier))
    }

    fun getRecords(accountId: String, since: Long): RemoteRecords {
        val json = request("GET", "/api/records?since=$since", null, accountId = accountId)
        val records = buildList {
            val array = json.optJSONArray("records") ?: JSONArray()
            repeat(array.length()) { index ->
                val value = array.getJSONObject(index)
                add(ServerRecord(
                    id = value.getString("id"),
                    ciphertext = value.optString("ciphertext").decodeBase64(),
                    nonce = value.optString("nonce").decodeBase64(),
                    updatedAt = value.optLong("updatedAt", value.optLong("updated_at")),
                    deleted = value.optBoolean("deleted"),
                ))
            }
        }
        return RemoteRecords(records, json.optLong("serverTime", System.currentTimeMillis()))
    }

    fun postRecords(accountId: String, records: List<ServerRecord>) {
        records.chunked(500).forEach { batch ->
            val array = JSONArray()
            batch.forEach { row ->
                array.put(JSONObject()
                    .put("id", row.id)
                    .put("ciphertext", row.ciphertext.toBase64())
                    .put("nonce", row.nonce.toBase64())
                    .put("updatedAt", row.updatedAt)
                    .put("deleted", row.deleted))
            }
            request("POST", "/api/records", JSONObject().put("records", array), accountId = accountId)
        }
    }

    private fun request(
        method: String,
        path: String,
        body: JSONObject?,
        accountId: String = "",
        verifier: String = "",
    ): JSONObject {
        val connection = (URL(baseUrl + path).openConnection() as HttpURLConnection).apply {
            requestMethod = method
            connectTimeout = 10_000
            readTimeout = 10_000
            setRequestProperty("Accept", "application/json")
            if (accountId.isNotEmpty()) setRequestProperty("X-Account-Id", accountId)
            if (verifier.isNotEmpty()) setRequestProperty("X-Verifier", verifier)
            if (body != null) {
                doOutput = true
                setRequestProperty("Content-Type", "application/json")
            }
        }
        try {
            if (body != null) connection.outputStream.use { it.write(body.toString().toByteArray(Charsets.UTF_8)) }
            val status = connection.responseCode
            val stream = if (status in 200..299) connection.inputStream else connection.errorStream
            val response = stream?.bufferedReader()?.use { it.readText() }.orEmpty()
            if (status !in 200..299) throw IllegalStateException("HTTP $status: ${response.take(300)}")
            return if (response.isEmpty()) JSONObject() else JSONObject(response)
        } finally {
            connection.disconnect()
        }
    }

    private fun String.decodeBase64(): ByteArray =
        if (isEmpty() || this == "null") byteArrayOf() else Base64.decode(this, Base64.DEFAULT)

    private fun ByteArray.toBase64(): String = Base64.encodeToString(this, Base64.NO_WRAP)

    private companion object {
        fun normalizeBaseUrl(value: String): String {
            val normalized = value.trim().trimEnd('/')
            val uri = runCatching { URI(normalized) }.getOrNull()
                ?: throw IllegalArgumentException("Invalid sync server URL")
            val localHosts = setOf("localhost", "127.0.0.1", "10.0.2.2")
            require(uri.scheme.equals("https", ignoreCase = true) ||
                (uri.scheme.equals("http", ignoreCase = true) && uri.host in localHosts)) {
                "Sync server must use HTTPS"
            }
            require(uri.host != null && uri.rawUserInfo == null && uri.rawQuery == null && uri.rawFragment == null) {
                "Invalid sync server URL"
            }
            return normalized
        }
    }
}
