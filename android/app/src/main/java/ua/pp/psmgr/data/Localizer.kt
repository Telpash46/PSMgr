package ua.pp.psmgr.data

import android.content.Context
import org.json.JSONObject
import java.util.Locale

class Localizer(context: Context) {
    val languages = listOf("system", "en", "ru", "ua", "pl", "el")

    private val dictionaries = languages.filterNot { it == "system" }.associateWith { language ->
        context.assets.open("i18n/$language.json").bufferedReader().use { JSONObject(it.readText()) }
    }

    private val sourceKeys = buildMap {
        listOf("en", "ru").forEach { language ->
            val dictionary = dictionaries.getValue(language)
            val keys = dictionary.keys()
            while (keys.hasNext()) {
                val key = keys.next()
                val value = dictionary.optString(key)
                if (value.isNotEmpty()) putIfAbsent(value, key)
            }
        }
    }

    fun translate(russian: String, english: String, selectedLanguage: String): String {
        val language = if (selectedLanguage == "system") {
            when (Locale.getDefault().language) {
                "ru" -> "ru"
                "uk" -> "ua"
                "pl" -> "pl"
                "el" -> "el"
                else -> "en"
            }
        } else selectedLanguage
        if (language == "ru") return russian
        if (language == "en") return english

        val key = sourceKeys[russian] ?: sourceKeys[english]
            ?: sourceKeys[russian.replace(Regex("\\d+"), "%1")]
            ?: sourceKeys[english.replace(Regex("\\d+"), "%1")]
        val translated = key?.let { dictionaries[language]?.optString(it) }?.takeIf(String::isNotEmpty)
            ?: english
        val number = Regex("\\d+").find(russian)?.value ?: Regex("\\d+").find(english)?.value
        return if (number != null && translated.contains("%1")) translated.replace("%1", number) else translated
    }
}
