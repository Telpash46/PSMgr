package ua.pp.psmgr

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.WindowManager
import androidx.core.content.ContextCompat
import androidx.activity.compose.BackHandler
import androidx.activity.compose.setContent
import androidx.biometric.BiometricManager
import androidx.biometric.BiometricPrompt
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.selection.SelectionContainer
import androidx.compose.foundation.verticalScroll
import androidx.compose.foundation.Image
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.Checkbox
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.input.VisualTransformation
import androidx.compose.ui.unit.dp
import androidx.fragment.app.FragmentActivity
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import java.io.File
import java.io.IOException
import ua.pp.psmgr.data.AccountMeta
import ua.pp.psmgr.data.BiometricUnlock
import ua.pp.psmgr.data.Localizer
import ua.pp.psmgr.data.PinUnlock
import ua.pp.psmgr.data.VaultEntry
import ua.pp.psmgr.data.VaultRepository

private enum class Page { Welcome, Seed, Verify, Restore, Cloud, PinSetup, PinUnlock, Locked, Vault, Settings }

class MainActivity : FragmentActivity() {
    companion object {
        private const val CRASH_REPORT_FILE = "last-crash.txt"
        private var crashReporterInstalled = false
    }

    private lateinit var repository: VaultRepository
    private lateinit var pinUnlock: PinUnlock
    private lateinit var biometricUnlock: BiometricUnlock
    private lateinit var localizer: Localizer
    private var currentLanguage = "system"
    private var masterKey: ByteArray? = null
    private var accountId: String = ""
    private var clipboardValue = ""
    private var lockAfterMinutes = 5
    private var securePageActive = false
    private var lockRunnable: Runnable? = null
    private val lockHandler = Handler(Looper.getMainLooper())

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.setFlags(WindowManager.LayoutParams.FLAG_SECURE, WindowManager.LayoutParams.FLAG_SECURE)
        installCrashReporter()
        val crashReportFile = File(filesDir, CRASH_REPORT_FILE)
        if (crashReportFile.isFile) {
            val crashReport = crashReportFile.readText()
            setContent {
                MaterialTheme {
                    StartupCrashScreen(
                        report = crashReport,
                        onCopy = {
                            val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
                            clipboard.setPrimaryClip(ClipData.newPlainText("PSMgr crash report", crashReport))
                        },
                        onRetry = {
                            if (crashReportFile.delete()) recreate()
                            else {
                                Log.e("PSMgr", "Could not clear previous crash report")
                                android.widget.Toast.makeText(
                                    this,
                                    "Could not clear the previous crash report.",
                                    android.widget.Toast.LENGTH_LONG,
                                ).show()
                            }
                        },
                    )
                }
            }
            return
        }
        repository = VaultRepository(applicationContext)
        pinUnlock = PinUnlock(applicationContext)
        biometricUnlock = BiometricUnlock(applicationContext)
        localizer = Localizer(applicationContext)
        currentLanguage = getSharedPreferences("settings", Context.MODE_PRIVATE)
            .getString("language", "system") ?: "system"
        lockAfterMinutes = getSharedPreferences("settings", Context.MODE_PRIVATE).getInt("auto_lock", 5)
        setContent { PSMgrApp() }
    }

    @Synchronized
    private fun installCrashReporter() {
        if (crashReporterInstalled) return
        val previousHandler = Thread.getDefaultUncaughtExceptionHandler()
        Thread.setDefaultUncaughtExceptionHandler { thread, error ->
            try {
                val report = buildString {
                    appendLine("PSMgr crash report")
                    appendLine("Android ${android.os.Build.VERSION.RELEASE} (API ${android.os.Build.VERSION.SDK_INT})")
                    appendLine()
                    append(error.stackTraceToString().take(16_384))
                }
                File(filesDir, CRASH_REPORT_FILE).writeText(report)
            } catch (writeError: IOException) {
                Log.e("PSMgr", "Could not save crash report", writeError)
            }
            if (previousHandler != null) {
                previousHandler.uncaughtException(thread, error)
            } else {
                android.os.Process.killProcess(android.os.Process.myPid())
                kotlin.system.exitProcess(10)
            }
        }
        crashReporterInstalled = true
    }

    override fun onUserInteraction() {
        super.onUserInteraction()
        resetAutoLock()
    }

    override fun onStop() {
        super.onStop()
        lockRunnable?.let(lockHandler::removeCallbacks)
        lockRunnable = null
        if (masterKey != null && securePageActive && lockAfterMinutes > 0) {
            masterKey?.fill(0)
            masterKey = null
            clearClipboard(this)
            lockGeneration++
        }
    }

    private fun resetAutoLock() {
        lockRunnable?.let(lockHandler::removeCallbacks)
        if (lockAfterMinutes <= 0 || masterKey == null) return
        if (!securePageActive) return
        lockRunnable = Runnable {
            masterKey?.fill(0)
            masterKey = null
            clearClipboard(this@MainActivity)
            // PSMgrApp observes this generation and changes to the lock page.
            lockGeneration++
        }
        lockHandler.postDelayed(lockRunnable!!, lockAfterMinutes * 60_000L)
    }

    private var lockGeneration by mutableStateOf(0)

    private fun authenticateBiometric(setup: Boolean, callback: (ByteArray?, String?) -> Unit) {
        val available = BiometricManager.from(this).canAuthenticate(BiometricManager.Authenticators.BIOMETRIC_STRONG)
        if (available != BiometricManager.BIOMETRIC_SUCCESS) {
            callback(null, tr("Биометрия недоступна на этом устройстве.", "Biometrics are unavailable on this device."))
            return
        }
        val cipher = try {
            if (setup) biometricUnlock.encryptionCipher() else biometricUnlock.decryptionCipher()
        } catch (error: Exception) {
            callback(null, error.message)
            return
        }
        val prompt = BiometricPrompt(this, ContextCompat.getMainExecutor(this),
            object : BiometricPrompt.AuthenticationCallback() {
                override fun onAuthenticationSucceeded(result: BiometricPrompt.AuthenticationResult) {
                    try {
                        val authenticatedCipher = result.cryptoObject?.cipher ?: error("Biometric cipher unavailable")
                        if (setup) {
                            val key = masterKey ?: error("Vault is locked")
                            biometricUnlock.store(authenticatedCipher, key, accountId)
                            callback(key.copyOf(), null)
                        } else {
                            val meta = repository.store.loadAccount() ?: error("No local account")
                            callback(biometricUnlock.unwrap(authenticatedCipher, meta.accountId), null)
                        }
                    } catch (error: Exception) {
                        callback(null, error.message)
                    }
                }

                override fun onAuthenticationError(errorCode: Int, errString: CharSequence) {
                    callback(null, errString.toString())
                }
            })
        val promptInfo = BiometricPrompt.PromptInfo.Builder()
            .setTitle(tr("Разблокировка PSMgr", "Unlock PSMgr"))
            .setSubtitle(tr("Подтвердите личность", "Verify your identity"))
            .setAllowedAuthenticators(BiometricManager.Authenticators.BIOMETRIC_STRONG)
            .setNegativeButtonText(tr("Отмена", "Cancel"))
            .build()
        prompt.authenticate(promptInfo, BiometricPrompt.CryptoObject(cipher))
    }

    @Composable
    private fun StartupCrashScreen(report: String, onCopy: () -> Unit, onRetry: () -> Unit) {
        var copied by remember { mutableStateOf(false) }
        Column(
            Modifier.fillMaxSize().padding(20.dp).verticalScroll(rememberScrollState()),
            verticalArrangement = Arrangement.spacedBy(12.dp),
        ) {
            Text("PSMgr остановился / PSMgr stopped unexpectedly", style = MaterialTheme.typography.titleLarge)
            Text("Отчёт хранится только на телефоне. Проверьте его перед отправкой: он содержит технические сведения.")
            Button(onClick = { onCopy(); copied = true }, modifier = Modifier.fillMaxWidth()) {
                Text(if (copied) "Скопировано / Copied" else "Скопировать отчёт / Copy report")
            }
            OutlinedButton(onClick = onRetry, modifier = Modifier.fillMaxWidth()) {
                Text("Попробовать открыть снова / Try again")
            }
            SelectionContainer {
                Text(report, style = MaterialTheme.typography.bodySmall)
            }
        }
    }

    @OptIn(ExperimentalMaterial3Api::class)
    @Composable
    private fun PSMgrApp() {
        val context = LocalContext.current
        val preferences = remember { getSharedPreferences("settings", Context.MODE_PRIVATE) }
        val dark = remember { mutableStateOf(preferences.getBoolean("dark_theme", false)) }
        var language by remember { mutableStateOf(preferences.getString("language", "system") ?: "system") }
        var serverUrl by remember { mutableStateOf(preferences.getString("server_url", "https://api.psmgr.pp.ua") ?: "https://api.psmgr.pp.ua") }
        var page by remember { mutableStateOf(Page.Welcome) }
        var seed by remember { mutableStateOf("") }
        var seedInput by remember { mutableStateOf("") }
        var cloudPassword by remember { mutableStateOf("") }
        var cloudConfirm by remember { mutableStateOf("") }
        var cloudEnabled by remember { mutableStateOf(false) }
        var cloudUnlock by remember { mutableStateOf(false) }
        var cloudChangeMode by remember { mutableStateOf(false) }
        var pendingMeta by remember { mutableStateOf<AccountMeta?>(null) }
        var search by remember { mutableStateOf("") }
        var group by remember { mutableStateOf("") }
        var reveal by remember { mutableStateOf(false) }
        var showEntryDialog by remember { mutableStateOf(false) }
        var editing by remember { mutableStateOf<VaultEntry?>(null) }
        var selected by remember { mutableStateOf<VaultEntry?>(null) }
        var deletePending by remember { mutableStateOf<VaultEntry?>(null) }
        var logoutConfirm by remember { mutableStateOf(false) }
        var toast by remember { mutableStateOf("") }
        var busy by remember { mutableStateOf(false) }
        var pin by remember { mutableStateOf("") }
        var pinConfirm by remember { mutableStateOf("") }
        var verifyPositions by remember { mutableStateOf(listOf<Int>()) }
        var verifyWords by remember { mutableStateOf(listOf("", "", "")) }
        var autoLock by remember { mutableStateOf(preferences.getInt("auto_lock", 5)) }
        var clipboardTimeout by remember { mutableStateOf(preferences.getInt("clipboard_timeout", 30)) }
        var syncMinutes by remember { mutableStateOf(preferences.getInt("sync_interval", 1)) }
        var entries by remember { mutableStateOf<List<VaultEntry>>(emptyList()) }
        var hasLocalAccount by remember { mutableStateOf(repository.store.loadAccount() != null) }
        var syncGeneration by remember { mutableStateOf(0) }

        fun message(value: String) { toast = value }

        fun openVault(sync: Boolean) {
            val key = masterKey ?: return
            busy = true
            lifecycleScope.launch {
                try {
                    if (sync) entries = repository.sync(accountId, key)
                    else entries = repository.entries(key)
                    hasLocalAccount = repository.store.loadAccount() != null
                    page = Page.Vault
                    message(if (sync) tr("Синхронизировано", "Synced") else "")
                } catch (error: Exception) {
                    entries = repository.entries(key)
                    hasLocalAccount = repository.store.loadAccount() != null
                    page = Page.Vault
                    message(tr("Локальные данные загружены; синхронизация не удалась: ", "Loaded local vault; sync failed: ") + error.message.orEmpty())
                } finally {
                    busy = false
                }
            }
        }

        fun persistEntry(entry: VaultEntry) {
            val key = masterKey ?: return
            lifecycleScope.launch {
                try {
                    repository.saveEntry(key, entry)
                    entries = repository.entries(key)
                    showEntryDialog = false
                    editing = null
                    selected = null
                    try {
                        entries = repository.sync(accountId, key)
                        message(tr("Синхронизировано", "Synced"))
                    } catch (_: Exception) {
                        message(tr("Нет подключения. Изменения сохранены локально.", "Offline. Changes are saved locally."))
                    }
                } catch (error: Exception) {
                    message(tr("Не удалось сохранить запись: ", "Could not save entry: ") + error.message.orEmpty())
                }
            }
        }

        fun beginRestore(phrase: String) {
            busy = true
            lifecycleScope.launch {
                try {
                    val identity = repository.crypto.identityFromMnemonic(phrase)
                    seed = identity.mnemonic
                    accountId = identity.accountId
                    masterKey?.fill(0)
                    masterKey = identity.masterKey
                    val result = repository.lookupRecovery(accountId)
                    if (result.hasCloudPassword) {
                        pendingMeta = result.meta
                        cloudUnlock = true
                        cloudEnabled = true
                        page = Page.Cloud
                    } else {
                        repository.persistLocalAccount(accountId)
                        hasLocalAccount = true
                        openVault(sync = result.found)
                    }
                } catch (error: Exception) {
                    message(tr("Не удалось восстановить хранилище: ", "Could not restore vault: ") + error.message.orEmpty())
                } finally {
                    busy = false
                }
            }
        }

        LaunchedEffect(lockGeneration) {
            if (masterKey == null && accountId.isNotEmpty() && (page == Page.Vault || page == Page.Settings)) page = Page.Locked
        }

        LaunchedEffect(page) {
            securePageActive = page == Page.Vault || page == Page.Settings
            if (securePageActive) resetAutoLock()
            else {
                lockRunnable?.let(lockHandler::removeCallbacks)
                lockRunnable = null
            }
        }

        LaunchedEffect(masterKey, syncMinutes, syncGeneration, page) {
            if (masterKey == null || page != Page.Vault) return@LaunchedEffect
            while (true) {
                delay(syncMinutes.coerceAtLeast(1) * 60_000L)
                val key = masterKey ?: return@LaunchedEffect
                try {
                    entries = repository.sync(accountId, key)
                    message(tr("Синхронизировано", "Synced"))
                } catch (error: Exception) {
                    message(tr("Нет подключения. Изменения сохранены локально.", "Offline. Changes are saved locally."))
                }
            }
        }

        BackHandler(enabled = page != Page.Welcome && page != Page.Vault) {
            page = when (page) {
                Page.Seed -> Page.Welcome
                Page.Verify -> Page.Seed
                Page.Restore -> Page.Welcome
                Page.Cloud -> when {
                    cloudUnlock -> Page.Restore
                    cloudChangeMode -> Page.Settings
                    else -> Page.Verify
                }
                Page.PinSetup -> Page.Vault
                Page.PinUnlock, Page.Locked -> Page.Welcome
                Page.Settings -> Page.Vault
                else -> Page.Vault
            }
        }

        MaterialTheme(colorScheme = if (dark.value) darkColorScheme() else lightColorScheme()) {
            Scaffold { padding ->
                Column(
                    Modifier.fillMaxSize().padding(padding).padding(horizontal = 20.dp, vertical = 14.dp)
                        .then(if (page == Page.Vault) Modifier else Modifier.verticalScroll(rememberScrollState())),
                    verticalArrangement = Arrangement.spacedBy(12.dp),
                ) {
                    Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                        Image(
                            painter = painterResource(R.drawable.psmgr_logo),
                            contentDescription = "PSMgr",
                            modifier = Modifier.width(40.dp).height(40.dp),
                        )
                        Spacer(Modifier.width(10.dp))
                        Text("PSMgr", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.Bold)
                        Spacer(Modifier.weight(1f))
                        if (page == Page.Vault || page == Page.Settings) {
                            TextButton(onClick = { page = if (page == Page.Vault) Page.Settings else Page.Vault }) {
                                Text(if (page == Page.Vault) tr("Настройки", "Settings") else tr("Назад", "Back"))
                            }
                            TextButton(onClick = {
                                masterKey?.fill(0)
                                masterKey = null
                                clearClipboard(context)
                                page = Page.Locked
                            }) { Text(tr("Блокировка", "Lock")) }
                        }
                    }

                    when (page) {
                        Page.Welcome -> {
                            Heading(tr("Ваши ключи. Ваше хранилище. Везде.", "Your keys. Your vault. Everywhere."),
                                tr("Сид-фраза из 12 слов — единственный способ восстановить хранилище. Храните её офлайн.",
                                    "Your 12-word recovery phrase is the only way to restore your vault. Keep it offline."))
                            if (hasLocalAccount) {
                                Text(tr("На устройстве уже есть локальное хранилище. Чтобы восстановить другую учётную запись, сначала очистите его.",
                                    "A local vault already exists. Clear it before restoring a different account."))
                                OutlinedButton(onClick = { logoutConfirm = true }, modifier = Modifier.fillMaxWidth()) {
                                    Text(tr("Очистить локальное хранилище", "Clear local vault"))
                                }
                            }
                            Button(onClick = {
                                seed = repository.crypto.generateMnemonic()
                                seedInput = ""
                                page = Page.Seed
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Создать новое хранилище", "Create a new vault")) }
                            OutlinedButton(onClick = { seedInput = ""; page = Page.Restore }, modifier = Modifier.fillMaxWidth()) {
                                Text(tr("Восстановить по сид-фразе", "Restore from recovery phrase"))
                            }
                            if (pinUnlock.isConfigured()) {
                                OutlinedButton(onClick = { pin = ""; page = Page.PinUnlock }, modifier = Modifier.fillMaxWidth()) {
                                    Text(tr("Открыть через PIN", "Unlock with PIN"))
                                }
                            }
                            if (biometricUnlock.isConfigured()) {
                                OutlinedButton(onClick = {
                                    authenticateBiometric(false) { key, error ->
                                        if (key == null) message(error ?: tr("Не удалось разблокировать.", "Could not unlock."))
                                        else lifecycleScope.launch {
                                            try {
                                                val meta = repository.store.loadAccount() ?: error("No local account")
                                                accountId = meta.accountId
                                                masterKey = key
                                                openVault(sync = true)
                                            } catch (failure: Exception) { message(failure.message.orEmpty()) }
                                        }
                                    }
                                }, modifier = Modifier.fillMaxWidth()) { Text(tr("Открыть биометрией", "Unlock with biometrics")) }
                            }
                        }
                        Page.Seed -> {
                            Heading(tr("Сохраните фразу восстановления", "Save your recovery phrase"),
                                tr("Запишите эти 12 слов по порядку. Это единственный способ вернуться в свою учётную запись.",
                                    "Write these 12 words down in order. This is the only way to restore your account."))
                            Card(Modifier.fillMaxWidth()) {
                                Text(seed, Modifier.padding(18.dp), style = MaterialTheme.typography.titleMedium)
                            }
                            OutlinedButton(onClick = {
                                copy(context, seed, clipboardTimeout)
                                message(tr("Фраза скопирована; буфер очистится автоматически.", "Phrase copied; clipboard will clear automatically."))
                            }) { Text(tr("Копировать фразу", "Copy phrase")) }
                            Button(onClick = {
                                verifyPositions = (0 until 12).shuffled().take(3)
                                verifyWords = listOf("", "", "")
                                page = Page.Verify
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Я сохранил её", "I saved it")) }
                        }
                        Page.Verify -> {
                            Heading(tr("Подтвердите фразу", "Verify your phrase"),
                                tr("Введите запрошенные слова, чтобы убедиться, что вы сохранили их правильно.",
                                    "Enter the requested words to confirm that you saved them correctly."))
                            verifyPositions.forEachIndexed { index, position ->
                                OutlinedTextField(
                                    value = verifyWords[index],
                                    onValueChange = { value -> verifyWords = verifyWords.toMutableList().also { it[index] = value } },
                                    label = { Text(tr("Слово №${position + 1}", "Word #${position + 1}")) },
                                    modifier = Modifier.fillMaxWidth(),
                                )
                            }
                            Button(onClick = {
                                val words = seed.split(" ")
                                if (verifyPositions.indices.any { verifyWords[it].trim().lowercase() != words[verifyPositions[it]] }) {
                                    message(tr("Одно из слов не совпадает. Попробуйте ещё раз.", "A word does not match. Try again."))
                                } else {
                                    busy = true
                                    lifecycleScope.launch {
                                        try {
                                            val identity = repository.crypto.identityFromMnemonic(seed)
                                            accountId = identity.accountId
                                            masterKey?.fill(0)
                                            masterKey = identity.masterKey
                                            repository.persistLocalAccount(accountId)
                                            hasLocalAccount = true
                                            pendingMeta = AccountMeta(accountId)
                                            cloudUnlock = false
                                            cloudChangeMode = false
                                            cloudEnabled = false
                                            page = Page.Cloud
                                        } catch (error: Exception) {
                                            message(error.message.orEmpty())
                                        } finally {
                                            busy = false
                                        }
                                    }
                                }
                            }, modifier = Modifier.fillMaxWidth(), enabled = !busy) { Text(tr("Проверить", "Verify")) }
                        }
                        Page.Restore -> {
                            Heading(tr("Введите фразу восстановления", "Enter your recovery phrase"),
                                tr("Введите 12 или 24 английских слова, разделённые пробелами.", "Enter 12 or 24 English words separated by spaces."))
                            OutlinedTextField(seedInput, { seedInput = it }, modifier = Modifier.fillMaxWidth(), minLines = 4,
                                label = { Text(tr("Сид-фраза", "Recovery phrase")) })
                            Button(onClick = { beginRestore(seedInput) }, modifier = Modifier.fillMaxWidth(), enabled = !busy) {
                                Text(if (busy) tr("Проверка…", "Checking…") else tr("Продолжить", "Continue"))
                            }
                        }
                        Page.Cloud -> {
                            Heading(
                                if (cloudUnlock) tr("Введите облачный пароль", "Enter cloud password")
                                else tr("Облачная синхронизация (необязательно)", "Cloud sync (optional)"),
                                tr("Сервер хранит только зашифрованные записи. Для восстановления понадобятся сид-фраза и облачный пароль.",
                                    "The server stores encrypted records only. Recovery requires your phrase and cloud password."),
                            )
                            if (!cloudUnlock) {
                                Row(verticalAlignment = Alignment.CenterVertically) {
                                    Checkbox(cloudEnabled, { cloudEnabled = it })
                                    Text(tr("Защитить синхронизацию облачным паролем", "Protect cloud sync with a password"))
                                }
                            }
                            if (cloudUnlock || cloudEnabled) {
                                OutlinedTextField(
                                    cloudPassword, { cloudPassword = it },
                                    label = { Text(tr("Облачный пароль", "Cloud password")) },
                                    visualTransformation = PasswordVisualTransformation(),
                                    modifier = Modifier.fillMaxWidth(),
                                )
                                if (!cloudUnlock) OutlinedTextField(
                                    cloudConfirm, { cloudConfirm = it },
                                    label = { Text(tr("Подтвердите пароль", "Confirm password")) },
                                    visualTransformation = PasswordVisualTransformation(),
                                    modifier = Modifier.fillMaxWidth(),
                                )
                            }
                            Button(onClick = {
                                val key = masterKey ?: return@Button
                                if (cloudUnlock) {
                                    val meta = pendingMeta ?: return@Button
                                    if (cloudPassword.isEmpty()) { message(tr("Введите пароль.", "Enter your password.")); return@Button }
                                    busy = true
                                    lifecycleScope.launch {
                                        try {
                                            repository.unlockCloud(accountId, key, meta, cloudPassword)
                                            cloudPassword = ""
                                            openVault(sync = true)
                                        } catch (error: Exception) {
                                            message(tr("Неверный облачный пароль или ошибка сети: ", "Wrong cloud password or network error: ") + error.message.orEmpty())
                                        } finally { busy = false }
                                    }
                                } else {
                                    if (cloudEnabled && cloudPassword.length < 10) {
                                        message(tr("Пароль должен содержать не менее 10 символов.", "Password must be at least 10 characters."))
                                    } else if (cloudEnabled && cloudPassword != cloudConfirm) {
                                        message(tr("Пароли не совпадают.", "Passwords do not match."))
                                    } else {
                                        busy = true
                                        lifecycleScope.launch {
                                            try {
                                                repository.createCloudMeta(accountId, key, if (cloudEnabled) cloudPassword else null)
                                                cloudPassword = ""; cloudConfirm = ""
                                                if (cloudChangeMode) {
                                                    cloudChangeMode = false
                                                    page = Page.Settings
                                                    message(tr("Настройки сохранены.", "Settings saved."))
                                                } else openVault(sync = true)
                                            } catch (error: Exception) {
                                                if (cloudChangeMode) {
                                                    message(tr("Не удалось обновить настройки облака: ", "Could not update cloud settings: ") + error.message.orEmpty())
                                                } else {
                                                    message(tr("Хранилище сохранено локально, сервер недоступен: ", "Vault is local; server unavailable: ") + error.message.orEmpty())
                                                    openVault(sync = false)
                                                }
                                            } finally { busy = false }
                                        }
                                    }
                                }
                            }, modifier = Modifier.fillMaxWidth(), enabled = !busy) {
                                Text(if (busy) tr("Обработка…", "Working…") else tr("Продолжить", "Continue"))
                            }
                            if (cloudChangeMode) {
                                OutlinedButton(onClick = { cloudChangeMode = false; page = Page.Settings },
                                    modifier = Modifier.fillMaxWidth()) { Text(tr("Отмена", "Cancel")) }
                            } else if (!cloudUnlock) OutlinedButton(onClick = {
                                lifecycleScope.launch {
                                    try { repository.createCloudMeta(accountId, masterKey!!, null); openVault(sync = true) }
                                    catch (error: Exception) { message(tr("Сервер недоступен; записи останутся на устройстве.", "Server unavailable; entries will remain on this device.")); openVault(false) }
                                }
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Пока пропустить", "Skip for now")) }
                        }
                        Page.PinSetup -> {
                            Heading(tr("Настроить быстрый вход", "Set up quick unlock"),
                                tr("PIN хранится только на этом устройстве и защищён Android Keystore.", "The PIN is device-only and protected by Android Keystore."))
                            OutlinedTextField(pin, { pin = it.filter(Char::isDigit).take(12) },
                                label = { Text(tr("PIN (не менее 4 цифр)", "PIN (at least 4 digits)")) },
                                visualTransformation = PasswordVisualTransformation(), modifier = Modifier.fillMaxWidth())
                            OutlinedTextField(pinConfirm, { pinConfirm = it.filter(Char::isDigit).take(12) },
                                label = { Text(tr("Подтвердите PIN", "Confirm PIN")) },
                                visualTransformation = PasswordVisualTransformation(), modifier = Modifier.fillMaxWidth())
                            Button(onClick = {
                                try {
                                    if (pin != pinConfirm) error(tr("PIN не совпадают.", "PINs do not match."))
                                    pinUnlock.configure(pin, masterKey ?: error("Vault is locked"), accountId)
                                    pin = ""; pinConfirm = ""; page = Page.Settings
                                    message(tr("Быстрый вход настроен.", "Quick unlock configured."))
                                } catch (error: Exception) { message(error.message.orEmpty()) }
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Сохранить PIN", "Save PIN")) }
                        }
                        Page.PinUnlock, Page.Locked -> {
                            Heading(tr("Хранилище заблокировано", "Vault locked"),
                                tr("Введите PIN, чтобы открыть хранилище на этом устройстве.", "Enter your PIN to unlock this device."))
                            OutlinedTextField(pin, { pin = it.filter(Char::isDigit).take(12) },
                                label = { Text(tr("PIN", "PIN")) },
                                visualTransformation = PasswordVisualTransformation(), modifier = Modifier.fillMaxWidth())
                            Button(onClick = {
                                try {
                                    val meta = repository.store.loadAccount() ?: error("No local account")
                                    val key = pinUnlock.unlock(pin, meta.accountId)
                                    accountId = meta.accountId
                                    masterKey = key
                                    pin = ""
                                    openVault(sync = true)
                                } catch (error: Exception) {
                                    pin = ""
                                    message(tr("Не удалось разблокировать. Проверьте PIN.", "Unlock failed. Check your PIN."))
                                }
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Разблокировать", "Unlock")) }
                            if (biometricUnlock.isConfigured()) OutlinedButton(onClick = {
                                authenticateBiometric(false) { key, error ->
                                    if (key == null) message(error ?: tr("Не удалось разблокировать.", "Could not unlock."))
                                    else lifecycleScope.launch {
                                        try {
                                            val meta = repository.store.loadAccount() ?: error("No local account")
                                            accountId = meta.accountId
                                            masterKey = key
                                            openVault(sync = true)
                                        } catch (failure: Exception) { message(failure.message.orEmpty()) }
                                    }
                                }
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Биометрия", "Biometrics")) }
                            TextButton(onClick = { seedInput = ""; page = Page.Restore }) {
                                Text(tr("Разблокировать по фразе восстановления", "Unlock with recovery phrase"))
                            }
                            TextButton(onClick = {
                                logoutConfirm = true
                            }) { Text(tr("Выйти и очистить устройство", "Log out and clear device")) }
                        }
                        Page.Vault -> {
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                OutlinedTextField(search, { search = it }, modifier = Modifier.weight(1f),
                                    label = { Text(tr("Поиск сервиса, логина или заметки", "Search service, login or note")) }, singleLine = true)
                                Spacer(Modifier.width(8.dp))
                                TextButton(onClick = {
                                    busy = true
                                    lifecycleScope.launch {
                                        try { entries = repository.sync(accountId, masterKey!!); message(tr("Синхронизировано", "Synced")) }
                                        catch (error: Exception) { message(tr("Не удалось синхронизировать: ", "Sync failed: ") + error.message.orEmpty()) }
                                        finally { busy = false }
                                    }
                                }) { Text(if (busy) "…" else tr("Синхр.", "Sync")) }
                            }
                            val groups = listOf("") + entries.map(VaultEntry::group).filter(String::isNotBlank).distinct().sorted()
                            Row(Modifier.fillMaxWidth().horizontalScroll(rememberScrollState())) {
                                groups.forEach { name ->
                                    TextButton(onClick = { group = name }) {
                                        Text(if (group == name) "• ${name.ifEmpty { tr("Все записи", "All entries") }}" else name.ifEmpty { tr("Все записи", "All entries") })
                                    }
                                }
                            }
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                Text("${entries.count { (group.isEmpty() || it.group == group) && matches(it, search) }} ${tr("записей", "entries")}")
                                Spacer(Modifier.weight(1f))
                                TextButton(onClick = { reveal = !reveal }) { Text(if (reveal) tr("Скрыть", "Hide") else tr("Показать", "Show")) }
                            }
                            val visible = entries.filter { (group.isEmpty() || it.group == group) && matches(it, search) }
                            if (visible.isEmpty()) {
                                Text(tr("Записей пока нет. Добавьте первую.", "No entries yet. Add your first one."))
                            } else {
                                LazyColumn(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                                    items(visible, key = VaultEntry::id) { entry ->
                                        Card(onClick = { selected = entry }, modifier = Modifier.fillMaxWidth()) {
                                            Column(Modifier.padding(14.dp)) {
                                                Text(entry.service, fontWeight = FontWeight.SemiBold)
                                                Text(entry.login, style = MaterialTheme.typography.bodyMedium)
                                                Text(if (reveal) entry.password else "••••••••", style = MaterialTheme.typography.bodySmall)
                                                if (entry.group.isNotEmpty()) Text(entry.group, style = MaterialTheme.typography.labelSmall)
                                            }
                                        }
                                    }
                                }
                            }
                            Button(onClick = { editing = null; showEntryDialog = true }, modifier = Modifier.fillMaxWidth()) {
                                Text(tr("＋ Новая запись", "＋ New entry"))
                            }
                        }
                        Page.Settings -> {
                            Heading(tr("Настройки", "Settings"), tr("Синхронизация, безопасность и внешний вид.", "Sync, security and appearance."))
                            SettingRow(tr("Язык", "Language")) {
                                TextButton(onClick = {
                                    val index = localizer.languages.indexOf(language).coerceAtLeast(0)
                                    currentLanguage = localizer.languages[(index + 1) % localizer.languages.size]
                                    language = currentLanguage
                                    preferences.edit().putString("language", language).apply()
                                }) { Text(languageName(language)) }
                            }
                            SettingRow(tr("Тёмная тема", "Dark theme")) {
                                Switch(dark.value, {
                                    dark.value = it
                                    preferences.edit().putBoolean("dark_theme", it).apply()
                                })
                            }
                            SettingRow(tr("Автоблокировка (минуты, 0 — выкл.)", "Auto-lock (minutes, 0 = off)")) {
                                NumberSetting(autoLock) {
                                    autoLock = it.coerceIn(0, 120)
                                    lockAfterMinutes = autoLock
                                    preferences.edit().putInt("auto_lock", autoLock).apply()
                                    resetAutoLock()
                                }
                            }
                            SettingRow(tr("Автосинхронизация (минуты)", "Auto-sync (minutes)")) {
                                NumberSetting(syncMinutes) {
                                    syncMinutes = it.coerceIn(1, 120)
                                    preferences.edit().putInt("sync_interval", syncMinutes).apply()
                                    syncGeneration++
                                }
                            }
                            SettingRow(tr("Очистка буфера (секунды, 0 — выкл.)", "Clear clipboard (seconds, 0 = off)")) {
                                NumberSetting(clipboardTimeout) {
                                    clipboardTimeout = it.coerceIn(0, 300)
                                    preferences.edit().putInt("clipboard_timeout", clipboardTimeout).apply()
                                }
                            }
                            OutlinedTextField(
                                value = serverUrl,
                                onValueChange = { serverUrl = it },
                                label = { Text(tr("Сервер синхронизации", "Sync server")) },
                                singleLine = true,
                                modifier = Modifier.fillMaxWidth(),
                            )
                            OutlinedButton(onClick = {
                                try {
                                    repository.setServerUrl(serverUrl)
                                    serverUrl = repository.serverUrl
                                    message(tr("Настройки сохранены.", "Settings saved."))
                                } catch (error: Exception) {
                                    message(error.message.orEmpty())
                                }
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Сохранить сервер", "Save server")) }
                            Button(onClick = { pin = ""; pinConfirm = ""; page = Page.PinSetup }, modifier = Modifier.fillMaxWidth()) {
                                Text(if (pinUnlock.isConfigured()) tr("Изменить PIN быстрого входа", "Change quick-unlock PIN")
                                    else tr("Настроить PIN быстрого входа", "Set up quick-unlock PIN"))
                            }
                            Button(onClick = {
                                authenticateBiometric(true) { _, error ->
                                    if (error == null) message(tr("Биометрический вход настроен.", "Biometric unlock configured."))
                                    else message(error)
                                }
                            }, modifier = Modifier.fillMaxWidth()) {
                                Text(if (biometricUnlock.isConfigured()) tr("Обновить биометрический вход", "Refresh biometric unlock")
                                    else tr("Настроить биометрический вход", "Set up biometric unlock"))
                            }
                            if (biometricUnlock.isConfigured()) OutlinedButton(onClick = {
                                biometricUnlock.clear()
                                message(tr("Биометрический вход отключён.", "Biometric unlock disabled."))
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Отключить биометрию", "Disable biometrics")) }
                            if (pinUnlock.isConfigured()) OutlinedButton(onClick = {
                                pinUnlock.clear()
                                message(tr("Быстрый вход отключён.", "Quick unlock disabled."))
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Отключить быстрый вход", "Disable quick unlock")) }
                            OutlinedButton(onClick = {
                                lifecycleScope.launch {
                                    try {
                                        val meta = repository.store.loadAccount() ?: error("No local account")
                                        pendingMeta = meta
                                        cloudUnlock = false
                                        cloudChangeMode = true
                                        cloudEnabled = meta.verifier.isNotEmpty()
                                        cloudPassword = ""; cloudConfirm = ""
                                        page = Page.Cloud
                                    } catch (error: Exception) { message(error.message.orEmpty()) }
                                }
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Изменить облачный пароль", "Change cloud password")) }
                            OutlinedButton(onClick = {
                                logoutConfirm = true
                            }, modifier = Modifier.fillMaxWidth()) { Text(tr("Выйти и очистить устройство", "Log out and clear device")) }
                        }
                    }
                    if (toast.isNotEmpty()) Text(toast, color = MaterialTheme.colorScheme.primary)
                }
            }
        }

        if (showEntryDialog) {
            EntryEditor(
                initial = editing,
                groups = entries.map(VaultEntry::group).filter(String::isNotBlank).distinct(),
                onDismiss = { showEntryDialog = false; editing = null },
                onSave = { service, login, password, note, entryGroup ->
                    val old = editing
                    persistEntry(VaultEntry(
                        id = old?.id ?: repository.crypto.uuid(),
                        service = service.trim(), login = login.trim(), password = password,
                        note = note, group = entryGroup.trim(), updatedAt = System.currentTimeMillis(),
                    ))
                },
                generate = { length, symbols, numbers -> repository.crypto.randomPassword(length, symbols, numbers) },
            )
        }
        selected?.let { entry ->
            AlertDialog(
                onDismissRequest = { selected = null },
                title = { Text(entry.service) },
                text = {
                    Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                        Text("${tr("Логин", "Login")}: ${entry.login}")
                        Text("${tr("Пароль", "Password")}: ${if (reveal) entry.password else "••••••••"}")
                        Text("${tr("Группа", "Group")}: ${entry.group.ifEmpty { tr("Все записи", "All entries") }}")
                        if (entry.note.isNotEmpty()) Text("${tr("Заметка", "Note")}: ${entry.note}")
                        TextButton(onClick = {
                            copy(context, entry.password, clipboardTimeout)
                            message(tr("Скопировано в буфер обмена.", "Copied to clipboard."))
                        }) { Text(tr("Копировать пароль", "Copy password")) }
                    }
                },
                confirmButton = { TextButton(onClick = { editing = entry; selected = null; showEntryDialog = true }) { Text(tr("Изменить", "Edit")) } },
                dismissButton = {
                    Row {
                        TextButton(onClick = { selected = null }) { Text(tr("Закрыть", "Close")) }
                        TextButton(onClick = {
                            selected = null
                            deletePending = entry
                        }) { Text(tr("Удалить", "Delete")) }
                    }
                },
            )
        }
        deletePending?.let { entry ->
            AlertDialog(
                onDismissRequest = { deletePending = null },
                title = { Text(tr("Удалить запись?", "Delete entry?")) },
                text = { Text(tr("Она будет удалена на всех ваших устройствах.", "This entry will be deleted on all your devices.")) },
                confirmButton = {
                    TextButton(onClick = {
                        deletePending = null
                        persistEntry(entry.copy(updatedAt = System.currentTimeMillis(), deleted = true))
                    }) { Text(tr("Удалить", "Delete")) }
                },
                dismissButton = { TextButton(onClick = { deletePending = null }) { Text(tr("Отмена", "Cancel")) } },
            )
        }
        if (logoutConfirm) {
            AlertDialog(
                onDismissRequest = { logoutConfirm = false },
                title = { Text(tr("Выйти и очистить устройство?", "Log out and clear this device?")) },
                text = { Text(tr("Локальная копия будет удалена. Облачные записи останутся, если синхронизация включена.",
                    "The local copy will be removed. Cloud records remain if sync is enabled.")) },
                confirmButton = {
                    TextButton(onClick = {
                        logoutConfirm = false
                        lifecycleScope.launch {
                            repository.logout()
                            pinUnlock.clear()
                            biometricUnlock.clear()
                            clearClipboard(context)
                            masterKey?.fill(0); masterKey = null; accountId = ""; entries = emptyList()
                            hasLocalAccount = false
                            page = Page.Welcome
                        }
                    }) { Text(tr("Выйти", "Log out")) }
                },
                dismissButton = { TextButton(onClick = { logoutConfirm = false }) { Text(tr("Отмена", "Cancel")) } },
            )
        }
    }

    @Composable
    private fun Heading(title: String, subtitle: String) {
        Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Text(title, style = MaterialTheme.typography.headlineSmall, fontWeight = FontWeight.SemiBold)
            Text(subtitle, style = MaterialTheme.typography.bodyMedium)
        }
    }

    @Composable
    private fun SettingRow(label: String, content: @Composable () -> Unit) {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
            Text(label, Modifier.weight(1f))
            content()
        }
    }

    @Composable
    private fun NumberSetting(value: Int, onValue: (Int) -> Unit) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            TextButton(onClick = { onValue(value - 1) }) { Text("−") }
            Text(value.toString())
            TextButton(onClick = { onValue(value + 1) }) { Text("+") }
        }
    }

    @Composable
    private fun EntryEditor(
        initial: VaultEntry?,
        groups: List<String>,
        onDismiss: () -> Unit,
        onSave: (String, String, String, String, String) -> Unit,
        generate: (Int, Boolean, Boolean) -> String,
    ) {
        var service by remember(initial) { mutableStateOf(initial?.service.orEmpty()) }
        var login by remember(initial) { mutableStateOf(initial?.login.orEmpty()) }
        var password by remember(initial) { mutableStateOf(initial?.password.orEmpty()) }
        var note by remember(initial) { mutableStateOf(initial?.note.orEmpty()) }
        var group by remember(initial) { mutableStateOf(initial?.group.orEmpty()) }
        var showPassword by remember { mutableStateOf(false) }
        var length by remember { mutableStateOf(20) }
        var symbols by remember { mutableStateOf(true) }
        var numbers by remember { mutableStateOf(true) }
        AlertDialog(
            onDismissRequest = onDismiss,
            title = { Text(if (initial == null) tr("Новая запись", "New entry") else tr("Редактировать запись", "Edit entry")) },
            text = {
                Column(Modifier.verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(service, { service = it }, label = { Text(tr("Сервис", "Service")) }, modifier = Modifier.fillMaxWidth())
                    OutlinedTextField(login, { login = it }, label = { Text(tr("Логин", "Login")) }, modifier = Modifier.fillMaxWidth())
                    OutlinedTextField(password, { password = it }, label = { Text(tr("Пароль", "Password")) },
                        visualTransformation = if (showPassword) VisualTransformation.None else PasswordVisualTransformation(),
                        modifier = Modifier.fillMaxWidth())
                    Row {
                        TextButton(onClick = { showPassword = !showPassword }) { Text(if (showPassword) tr("Скрыть", "Hide") else tr("Показать", "Show")) }
                        TextButton(onClick = { password = generate(length, symbols, numbers) }) { Text(tr("Сгенерировать", "Generate")) }
                    }
                    SettingRow(tr("Длина пароля", "Password length")) {
                        NumberSetting(length) { length = it.coerceIn(8, 64) }
                    }
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Checkbox(symbols, { symbols = it })
                        Text(tr("Символы", "Symbols"))
                        Spacer(Modifier.width(10.dp))
                        Checkbox(numbers, { numbers = it })
                        Text(tr("Цифры", "Numbers"))
                    }
                    OutlinedTextField(group, { group = it }, label = { Text(tr("Группа", "Group")) }, modifier = Modifier.fillMaxWidth())
                    if (groups.isNotEmpty()) Text(groups.joinToString(" · "), style = MaterialTheme.typography.labelSmall)
                    OutlinedTextField(note, { note = it }, label = { Text(tr("Заметка", "Note")) }, modifier = Modifier.fillMaxWidth(), minLines = 2)
                }
            },
            confirmButton = {
                TextButton(enabled = service.isNotBlank(), onClick = { onSave(service, login, password, note, group) }) {
                    Text(tr("Сохранить", "Save"))
                }
            },
            dismissButton = { TextButton(onClick = onDismiss) { Text(tr("Отмена", "Cancel")) } },
        )
    }

    private fun copy(context: Context, value: String, timeoutSeconds: Int) {
        val clipboard = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        val clip = ClipData.newPlainText("PSMgr secret", value)
        clipboard.setPrimaryClip(clip)
        clipboardValue = value
        if (timeoutSeconds > 0) {
            lifecycleScope.launch {
                delay(timeoutSeconds * 1000L)
                if (clipboard.primaryClip?.getItemAt(0)?.coerceToText(context)?.toString() == value) clearClipboard(context)
            }
        }
    }

    private fun clearClipboard(context: Context) {
        val clipboard = context.getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        if (clipboardValue.isNotEmpty() &&
            clipboard.primaryClip?.getItemAt(0)?.coerceToText(context)?.toString() == clipboardValue) {
            clipboard.setPrimaryClip(ClipData.newPlainText("", ""))
        }
        clipboardValue = ""
    }

    private fun matches(entry: VaultEntry, query: String): Boolean {
        if (query.isBlank()) return true
        return listOf(entry.service, entry.login, entry.group, entry.note).any { it.contains(query, ignoreCase = true) }
    }

    private fun languageName(language: String): String = when (language) {
        "en" -> "English"
        "ru" -> "Русский"
        "ua" -> "Українська"
        "pl" -> "Polski"
        "el" -> "Ελληνικά"
        else -> tr("Системный", "System default")
    }

    private fun tr(ru: String, en: String): String =
        localizer.translate(ru, en, currentLanguage)
}
