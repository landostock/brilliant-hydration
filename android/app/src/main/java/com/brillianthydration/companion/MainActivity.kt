// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.provider.OpenableColumns
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.AnimatedVisibility
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Surface
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalLocale
import androidx.compose.ui.res.pluralStringResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.core.net.toUri
import androidx.health.connect.client.HealthConnectClient
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import androidx.lifecycle.lifecycleScope
import io.rebble.pebblekit2.client.DefaultPebbleInfoRetriever
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.flow.catch
import kotlinx.coroutines.flow.flowOn
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.InputStreamReader
import java.text.NumberFormat
import java.time.Instant

class MainActivity : ComponentActivity() {
    private companion object {
        const val HEALTH_CONNECT_PROVIDER = "com.google.android.apps.healthdata"
    }

    private val store by lazy { HydrationStore.get(this) }
    private val updateChecker by lazy { GitHubUpdateChecker(this) }
    private var healthStatus by mutableStateOf(
        HealthConnectStatus(
            available = false,
            enabled = false,
            canWrite = false,
            canRestore = false,
            needsProviderUpdate = false,
        ),
    )
    private var watchConnected by mutableStateOf(false)
    private var busy by mutableStateOf(false)
    private var message by mutableStateOf<String?>(null)
    private var pendingCsvImport by mutableStateOf<HydrationImportPreview?>(null)
    private var requestedImportMode = HydrationImportMode.FILL_EMPTY
    private var updateResult by mutableStateOf<UpdateCheckResult?>(null)
    private var updateChecking by mutableStateOf(false)
    private var showUpdatePrompt by mutableStateOf(false)

    private val csvPicker = registerForActivityResult(
        ActivityResultContracts.OpenDocument(),
    ) { uri ->
        if (uri != null) {
            prepareCsvImport(uri, requestedImportMode)
        }
    }

    private val permissionLauncher = registerForActivityResult(
        HealthConnectSync.permissionContract,
    ) { granted ->
        val enabled = HealthConnectSync.writePermission in granted
        store.setHealthConnectEnabled(enabled)
        lifecycleScope.launch {
            if (enabled) {
                HealthConnectSync.restoreOwnRecords(this@MainActivity)
                HealthConnectSync.syncPending(this@MainActivity)
            }
            refreshHealthStatus()
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        observeWatchConnection()

        setContent {
            BrilliantTheme {
                val snapshot by store.snapshot.collectAsStateWithLifecycle()
                BrilliantHydrationScreen(
                    snapshot = snapshot,
                    healthStatus = healthStatus,
                    watchConnected = watchConnected,
                    busy = busy,
                    message = message,
                    onMessageShown = { message = null },
                    onSyncWatch = ::syncWatch,
                    onRestoreWatch = ::restoreWatch,
                    onHealthToggle = ::toggleHealthConnect,
                    onManageHealth = ::openHealthConnectSettings,
                    onManageHealthData = ::openHealthConnectData,
                    pendingCsvImport = pendingCsvImport,
                    onChooseCsv = ::chooseCsv,
                    onConfirmCsvImport = ::confirmCsvImport,
                    onDismissCsvImport = { pendingCsvImport = null },
                    onPrivacy = ::openPrivacy,
                    updateResult = updateResult,
                    updateChecking = updateChecking,
                    showUpdatePrompt = showUpdatePrompt,
                    onCheckForUpdates = { checkForUpdates(manual = true) },
                    onOpenUpdate = ::openUpdate,
                    onDismissUpdate = { showUpdatePrompt = false },
                )
            }
        }

        if (updateChecker.isAutomaticCheckDue()) {
            checkForUpdates(manual = false)
        }
    }

    override fun onResume() {
        super.onResume()
        lifecycleScope.launch {
            refreshHealthStatus()
            if (store.isHealthConnectEnabled()) {
                HealthConnectSync.restoreOwnRecords(this@MainActivity)
                HealthConnectSync.syncPending(this@MainActivity)
            }
        }
    }

    private fun observeWatchConnection() {
        lifecycleScope.launch {
            DefaultPebbleInfoRetriever(this@MainActivity)
                .getConnectedWatches()
                .flowOn(Dispatchers.IO)
                .catch { watchConnected = false }
                .collect { watches -> watchConnected = watches.isNotEmpty() }
        }
    }

    private suspend fun refreshHealthStatus() {
        healthStatus = HealthConnectSync.status(this)
    }

    private fun syncWatch() {
        runOperation(
            successMessage = getString(R.string.sync_requested),
            failureMessage = getString(R.string.sync_failed),
        ) {
            PebbleBridge.requestWatchSync(this)
        }
    }

    private fun restoreWatch() {
        runOperation(
            successMessage = getString(R.string.restore_sent),
            failureMessage = getString(R.string.restore_failed),
        ) {
            PebbleBridge.restoreBackup(this, startWatchApp = true)
        }
    }

    private fun toggleHealthConnect(enabled: Boolean) {
        if (!enabled) {
            store.setHealthConnectEnabled(false)
            lifecycleScope.launch { refreshHealthStatus() }
            return
        }

        if (!healthStatus.available) {
            if (healthStatus.needsProviderUpdate) {
                openHealthConnectStore()
            } else {
                message = getString(R.string.health_unavailable)
            }
            return
        }

        if (!healthStatus.canWrite) {
            permissionLauncher.launch(HealthConnectSync.requestedPermissions)
            return
        }

        store.setHealthConnectEnabled(true)
        lifecycleScope.launch {
            HealthConnectSync.restoreOwnRecords(this@MainActivity)
            HealthConnectSync.syncPending(this@MainActivity)
            refreshHealthStatus()
        }
    }

    private fun openHealthConnectSettings() {
        if (healthStatus.needsProviderUpdate) {
            openHealthConnectStore()
            return
        }
        runCatching {
            startActivity(Intent(HealthConnectClient.ACTION_HEALTH_CONNECT_SETTINGS))
        }.onFailure {
            openHealthConnectStore()
        }
    }

    private fun openHealthConnectStore() {
        val uri = "market://details?id=$HEALTH_CONNECT_PROVIDER".toUri()
        runCatching { startActivity(Intent(Intent.ACTION_VIEW, uri)) }
    }

    private fun openHealthConnectData() {
        runCatching {
            startActivity(HealthConnectClient.getHealthConnectManageDataIntent(this))
        }.onFailure {
            openHealthConnectSettings()
        }
    }

    private fun openPrivacy() {
        startActivity(Intent(this, PermissionsRationaleActivity::class.java))
    }

    private fun checkForUpdates(manual: Boolean) {
        if (updateChecking) return
        lifecycleScope.launch {
            updateChecking = true
            val result = withContext(Dispatchers.IO) {
                updateChecker.check(BuildConfig.VERSION_NAME)
            }
            updateResult = result
            updateChecking = false

            when (result) {
                is UpdateCheckResult.Available -> showUpdatePrompt = true
                UpdateCheckResult.Failed -> {
                    if (manual) message = getString(R.string.update_check_failed)
                }
                UpdateCheckResult.Current -> {
                    if (manual) message = getString(R.string.update_current)
                }
            }
        }
    }

    private fun openUpdate(release: AppRelease) {
        showUpdatePrompt = false
        runCatching {
            startActivity(Intent(Intent.ACTION_VIEW, release.releaseUrl.toUri()))
        }.onFailure {
            message = getString(R.string.update_open_failed)
        }
    }

    private fun chooseCsv(mode: HydrationImportMode) {
        if (busy) return
        requestedImportMode = mode
        csvPicker.launch(
            arrayOf(
                "text/csv",
                "text/comma-separated-values",
                "text/plain",
                "application/csv",
                "application/vnd.ms-excel",
            ),
        )
    }

    private fun prepareCsvImport(uri: Uri, mode: HydrationImportMode) {
        if (busy) return
        lifecycleScope.launch {
            busy = true
            val result = runCatching {
                withContext(Dispatchers.IO) {
                    val input = contentResolver.openInputStream(uri)
                        ?: throw HydrationCsvException(HydrationCsvError.FILE)
                    val rows = HydrationCsvImporter.readAndParse(
                        InputStreamReader(input, Charsets.UTF_8),
                    )
                    val preview = store.previewCsvImport(rows, mode)
                    HydrationImportPreview(
                        fileName = csvFileName(uri),
                        rows = rows,
                        mode = mode,
                        importable = preview.imported,
                        unchanged = preview.unchanged,
                    )
                }
            }
            result
                .onSuccess { pendingCsvImport = it }
                .onFailure { message = csvImportError(it) }
            busy = false
        }
    }

    private fun confirmCsvImport() {
        val preview = pendingCsvImport ?: return
        if (busy) return
        lifecycleScope.launch {
            busy = true
            val result = runCatching {
                withContext(Dispatchers.IO) {
                    store.importCsvRows(preview.rows, preview.mode)
                }
            }
            pendingCsvImport = null
            result
                .onSuccess { imported ->
                    runCatching { HealthConnectSync.syncPending(this@MainActivity) }
                    if (watchConnected && imported.imported > 0) {
                        runCatching {
                            PebbleBridge.restoreBackup(
                                context = this@MainActivity,
                                startWatchApp = true,
                            )
                        }
                    }
                    message = getString(
                        R.string.csv_import_complete,
                        imported.imported,
                        imported.unchanged,
                    )
                }
                .onFailure { message = csvImportError(it) }
            busy = false
        }
    }

    private fun csvFileName(uri: Uri): String {
        val displayName = runCatching {
            contentResolver.query(
                uri,
                arrayOf(OpenableColumns.DISPLAY_NAME),
                null,
                null,
                null,
            )?.use { cursor ->
                if (cursor.moveToFirst()) {
                    cursor.getString(cursor.getColumnIndexOrThrow(OpenableColumns.DISPLAY_NAME))
                } else {
                    null
                }
            }
        }.getOrNull()
        return displayName?.takeIf { it.isNotBlank() }
            ?: getString(R.string.csv_file_fallback)
    }

    private fun csvImportError(throwable: Throwable): String {
        val error = generateSequence(throwable) { it.cause }
            .filterIsInstance<HydrationCsvException>()
            .firstOrNull()
            ?: return getString(R.string.csv_read_failed)
        return when (error.reason) {
            HydrationCsvError.FILE -> getString(R.string.csv_read_failed)
            HydrationCsvError.INVALID_ROW ->
                getString(R.string.csv_row_invalid, error.lineNumber)
            HydrationCsvError.DUPLICATE_DATE ->
                getString(R.string.csv_duplicate_date, error.lineNumber)
            HydrationCsvError.OUT_OF_RANGE ->
                getString(R.string.csv_date_out_of_range, error.lineNumber)
        }
    }

    private fun runOperation(
        successMessage: String,
        failureMessage: String,
        block: suspend () -> Unit,
    ) {
        if (busy) return
        lifecycleScope.launch {
            busy = true
            runCatching { block() }
                .onSuccess { message = successMessage }
                .onFailure { message = failureMessage }
            busy = false
        }
    }
}

@Composable
private fun BrilliantHydrationScreen(
    snapshot: HydrationSnapshot,
    healthStatus: HealthConnectStatus,
    watchConnected: Boolean,
    busy: Boolean,
    message: String?,
    onMessageShown: () -> Unit,
    onSyncWatch: () -> Unit,
    onRestoreWatch: () -> Unit,
    onHealthToggle: (Boolean) -> Unit,
    onManageHealth: () -> Unit,
    onManageHealthData: () -> Unit,
    pendingCsvImport: HydrationImportPreview?,
    onChooseCsv: (HydrationImportMode) -> Unit,
    onConfirmCsvImport: () -> Unit,
    onDismissCsvImport: () -> Unit,
    onPrivacy: () -> Unit,
    updateResult: UpdateCheckResult?,
    updateChecking: Boolean,
    showUpdatePrompt: Boolean,
    onCheckForUpdates: () -> Unit,
    onOpenUpdate: (AppRelease) -> Unit,
    onDismissUpdate: () -> Unit,
) {
    val snackbarHostState = remember { SnackbarHostState() }
    var showRestoreConfirmation by remember { mutableStateOf(false) }

    LaunchedEffect(message) {
        if (message != null) {
            snackbarHostState.showSnackbar(message)
            onMessageShown()
        }
    }

    if (showRestoreConfirmation) {
        AlertDialog(
            onDismissRequest = { showRestoreConfirmation = false },
            title = { Text(stringResource(R.string.restore_title)) },
            text = { Text(stringResource(R.string.restore_explanation)) },
            confirmButton = {
                Button(
                    onClick = {
                        showRestoreConfirmation = false
                        onRestoreWatch()
                    },
                ) {
                    Text(stringResource(R.string.restore))
                }
            },
            dismissButton = {
                TextButton(onClick = { showRestoreConfirmation = false }) {
                    Text(stringResource(R.string.cancel))
                }
            },
        )
    }

    if (pendingCsvImport != null) {
        HydrationCsvImportDialog(
            preview = pendingCsvImport,
            busy = busy,
            onConfirm = onConfirmCsvImport,
            onDismiss = onDismissCsvImport,
        )
    }

    val availableUpdate = (updateResult as? UpdateCheckResult.Available)?.release
    if (showUpdatePrompt && availableUpdate != null) {
        AlertDialog(
            onDismissRequest = onDismissUpdate,
            title = { Text(stringResource(R.string.update_dialog_title)) },
            text = {
                Text(
                    stringResource(
                        R.string.update_dialog_body,
                        availableUpdate.versionName,
                    ),
                )
            },
            confirmButton = {
                Button(onClick = { onOpenUpdate(availableUpdate) }) {
                    Text(stringResource(R.string.view_update))
                }
            },
            dismissButton = {
                TextButton(onClick = onDismissUpdate) {
                    Text(stringResource(R.string.later))
                }
            },
        )
    }

    Scaffold(
        snackbarHost = { SnackbarHost(snackbarHostState) },
        containerColor = MaterialTheme.colorScheme.background,
    ) { contentPadding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(contentPadding)
                .verticalScroll(rememberScrollState()),
        ) {
            AppHeader(watchConnected)
            TodaySection(snapshot.today)
            HydrationHistorySection(snapshot)
            HorizontalDivider(color = MaterialTheme.colorScheme.outline.copy(alpha = 0.28f))
            ConnectionsSection(
                snapshot = snapshot,
                healthStatus = healthStatus,
                watchConnected = watchConnected,
                busy = busy,
                onSyncWatch = onSyncWatch,
                onRestoreWatch = { showRestoreConfirmation = true },
                onHealthToggle = onHealthToggle,
                onManageHealth = onManageHealth,
                onManageHealthData = onManageHealthData,
            )
            HorizontalDivider(color = MaterialTheme.colorScheme.outline.copy(alpha = 0.28f))
            HydrationCsvImportSection(
                busy = busy,
                onChooseCsv = onChooseCsv,
            )
            TextButton(
                onClick = onPrivacy,
                modifier = Modifier.padding(horizontal = 12.dp, vertical = 8.dp),
            ) {
                Text(stringResource(R.string.privacy_and_data))
            }
            HorizontalDivider(color = MaterialTheme.colorScheme.outline.copy(alpha = 0.28f))
            AppUpdateSection(
                result = updateResult,
                checking = updateChecking,
                onCheck = onCheckForUpdates,
                onOpenUpdate = onOpenUpdate,
            )
            Spacer(Modifier.height(24.dp))
        }
    }
}

@Composable
private fun AppUpdateSection(
    result: UpdateCheckResult?,
    checking: Boolean,
    onCheck: () -> Unit,
    onOpenUpdate: (AppRelease) -> Unit,
) {
    val available = (result as? UpdateCheckResult.Available)?.release
    val status = when {
        checking -> stringResource(R.string.update_checking)
        available != null -> stringResource(
            R.string.update_available,
            available.versionName,
        )
        result == UpdateCheckResult.Current -> stringResource(R.string.update_current)
        result == UpdateCheckResult.Failed -> stringResource(R.string.update_check_failed)
        else -> stringResource(R.string.update_github_description)
    }

    Column(modifier = Modifier.padding(top = 22.dp)) {
        SectionLabel(
            text = stringResource(R.string.app_updates),
            modifier = Modifier.padding(horizontal = 20.dp),
        )
        Spacer(Modifier.height(8.dp))
        ConnectionRow(
            title = stringResource(
                R.string.companion_version,
                BuildConfig.VERSION_NAME,
            ),
            subtitle = status,
            accent = if (available != null) WarmAmber else WaterCyan,
            trailing = {
                TextButton(
                    onClick = onCheck,
                    enabled = !checking,
                ) {
                    Text(stringResource(R.string.check_for_updates))
                }
            },
        )
        if (available != null) {
            Button(
                onClick = { onOpenUpdate(available) },
                modifier = Modifier.padding(start = 52.dp, end = 20.dp, bottom = 8.dp),
            ) {
                Text(stringResource(R.string.view_update))
            }
        }
        Text(
            text = stringResource(R.string.update_install_note),
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            style = MaterialTheme.typography.bodySmall,
            modifier = Modifier.padding(start = 52.dp, end = 20.dp, bottom = 10.dp),
        )
    }
}

@Composable
private fun AppHeader(watchConnected: Boolean) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(start = 20.dp, end = 20.dp, top = 24.dp, bottom = 18.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(14.dp)
                .clip(RoundedCornerShape(4.dp))
                .background(if (watchConnected) WaterCyan else MaterialTheme.colorScheme.outline),
        )
        Spacer(Modifier.width(10.dp))
        Text(
            text = stringResource(R.string.app_name),
            style = MaterialTheme.typography.titleLarge,
            fontWeight = FontWeight.Bold,
            modifier = Modifier.weight(1f),
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
        Text(
            text = if (watchConnected) {
                stringResource(R.string.watch_connected_short)
            } else {
                stringResource(R.string.watch_offline_short)
            },
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            style = MaterialTheme.typography.labelMedium,
        )
    }
}

@Composable
private fun TodaySection(today: HydrationDay?) {
    Surface(
        color = MaterialTheme.colorScheme.surface,
        modifier = Modifier.fillMaxWidth(),
    ) {
        Column(
            modifier = Modifier.padding(horizontal = 20.dp, vertical = 22.dp),
        ) {
            SectionLabel(stringResource(R.string.today))
            Spacer(Modifier.height(8.dp))
            Row(verticalAlignment = Alignment.Bottom) {
                Text(
                    text = formatVolume(today?.totalMl ?: 0),
                    style = MaterialTheme.typography.displaySmall,
                    fontWeight = FontWeight.Bold,
                )
                Spacer(Modifier.width(8.dp))
                Text(
                    text = stringResource(
                        R.string.of_goal,
                        formatVolume(today?.targetMl ?: 2000),
                    ),
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                    style = MaterialTheme.typography.bodyMedium,
                    modifier = Modifier.padding(bottom = 6.dp),
                )
            }
            Spacer(Modifier.height(18.dp))
            GoalProgress(
                totalMl = today?.totalMl ?: 0,
                targetMl = today?.targetMl ?: 2000,
            )
            AnimatedVisibility(visible = today == null) {
                Text(
                    text = stringResource(R.string.no_watch_data),
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                    style = MaterialTheme.typography.bodySmall,
                    modifier = Modifier.padding(top = 14.dp),
                )
            }
        }
    }
}

@Composable
private fun GoalProgress(totalMl: Int, targetMl: Int) {
    val progress = if (targetMl > 0) totalMl.toFloat() / targetMl else 0f
    val base = progress.coerceIn(0f, 1f)
    val over = (progress - 1f).coerceIn(0f, 1f)
    val description = stringResource(
        R.string.progress_description,
        (progress * 100f).toInt().coerceAtLeast(0),
    )
    Canvas(
        modifier = Modifier
            .fillMaxWidth()
            .height(12.dp)
            .semantics { contentDescription = description },
    ) {
        drawRoundRect(
            color = Color.Gray.copy(alpha = 0.22f),
            cornerRadius = androidx.compose.ui.geometry.CornerRadius(size.height / 2),
        )
        drawRoundRect(
            color = WaterCyan,
            size = Size(size.width * base, size.height),
            cornerRadius = androidx.compose.ui.geometry.CornerRadius(size.height / 2),
        )
        if (over > 0f) {
            drawRoundRect(
                color = WaterBlue,
                size = Size(size.width * over, size.height),
                cornerRadius = androidx.compose.ui.geometry.CornerRadius(size.height / 2),
            )
        }
    }
}

@Composable
private fun ConnectionsSection(
    snapshot: HydrationSnapshot,
    healthStatus: HealthConnectStatus,
    watchConnected: Boolean,
    busy: Boolean,
    onSyncWatch: () -> Unit,
    onRestoreWatch: () -> Unit,
    onHealthToggle: (Boolean) -> Unit,
    onManageHealth: () -> Unit,
    onManageHealthData: () -> Unit,
) {
    Column(modifier = Modifier.padding(top = 22.dp)) {
        SectionLabel(
            text = stringResource(R.string.connections),
            modifier = Modifier.padding(horizontal = 20.dp),
        )
        Spacer(Modifier.height(8.dp))
        ConnectionRow(
            title = stringResource(R.string.pebble_backup),
            subtitle = backupSubtitle(snapshot, watchConnected),
            accent = if (watchConnected) HealthyGreen else WarmAmber,
            trailing = {
                TextButton(onClick = onSyncWatch, enabled = watchConnected && !busy) {
                    Text(stringResource(R.string.sync_now))
                }
            },
        )
        Row(
            modifier = Modifier.padding(start = 52.dp, end = 12.dp, bottom = 10.dp),
        ) {
            TextButton(
                onClick = onRestoreWatch,
                enabled = watchConnected && snapshot.days.isNotEmpty() && !busy,
            ) {
                Text(stringResource(R.string.restore_to_watch))
            }
        }
        HorizontalDivider(
            modifier = Modifier.padding(start = 52.dp),
            color = MaterialTheme.colorScheme.outline.copy(alpha = 0.24f),
        )
        ConnectionRow(
            title = stringResource(R.string.health_connect),
            subtitle = healthSubtitle(healthStatus),
            accent = if (healthStatus.enabled && healthStatus.canWrite) HealthyGreen else WaterCyan,
            trailing = {
                Switch(
                    checked = healthStatus.enabled && healthStatus.canWrite,
                    onCheckedChange = onHealthToggle,
                    enabled = !busy,
                )
            },
        )
        if (healthStatus.available) {
            Text(
                text = stringResource(R.string.health_goals_local_only),
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                style = MaterialTheme.typography.bodySmall,
                modifier = Modifier.padding(start = 52.dp, end = 20.dp, bottom = 4.dp),
            )
        }
        TextButton(
            onClick = onManageHealth,
            enabled = healthStatus.available || healthStatus.needsProviderUpdate,
            modifier = Modifier.padding(start = 40.dp, bottom = 8.dp),
        ) {
            Text(
                stringResource(
                    if (healthStatus.needsProviderUpdate) {
                        R.string.update_health_connect
                    } else {
                        R.string.manage_access
                    },
                ),
            )
        }
        TextButton(
            onClick = onManageHealthData,
            enabled = healthStatus.available,
            modifier = Modifier.padding(start = 40.dp, bottom = 8.dp),
        ) {
            Text(stringResource(R.string.view_or_delete_health_data))
        }
    }
}

@Composable
private fun ConnectionRow(
    title: String,
    subtitle: String,
    accent: Color,
    trailing: @Composable () -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(horizontal = 20.dp, vertical = 14.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(12.dp)
                .clip(RoundedCornerShape(3.dp))
                .background(accent),
        )
        Spacer(Modifier.width(20.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text = title,
                style = MaterialTheme.typography.titleMedium,
                fontWeight = FontWeight.SemiBold,
            )
            Text(
                text = subtitle,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                style = MaterialTheme.typography.bodySmall,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
        }
        Spacer(Modifier.width(8.dp))
        trailing()
    }
}

@Composable
private fun backupSubtitle(
    snapshot: HydrationSnapshot,
    watchConnected: Boolean,
): String {
    if (snapshot.lastWatchSyncAt <= 0) {
        return if (watchConnected) {
            stringResource(R.string.waiting_for_first_sync)
        } else {
            stringResource(R.string.open_watch_to_sync)
        }
    }
    return pluralStringResource(
        R.plurals.days_secured,
        snapshot.days.size,
        snapshot.days.size,
        relativeTime(snapshot.lastWatchSyncAt),
    )
}

@Composable
private fun healthSubtitle(status: HealthConnectStatus): String =
    when {
        status.needsProviderUpdate -> stringResource(R.string.health_update_required)
        !status.available -> stringResource(R.string.health_unavailable)
        status.enabled && status.canWrite && status.canRestore ->
            stringResource(R.string.health_connected_and_restorable)
        status.enabled && status.canWrite -> stringResource(R.string.health_connected)
        else -> stringResource(R.string.health_off)
    }

@Composable
internal fun SectionLabel(text: String, modifier: Modifier = Modifier) {
    val locale = LocalLocale.current.platformLocale
    Text(
        text = text.uppercase(locale),
        color = MaterialTheme.colorScheme.onSurfaceVariant,
        style = MaterialTheme.typography.labelMedium.copy(
            fontWeight = FontWeight.Bold,
            letterSpacing = 0.sp,
        ),
        modifier = modifier,
    )
}

@Composable
private fun formatVolume(milliliters: Int): String {
    val value = milliliters.toDouble() / 1000.0
    val formatter = NumberFormat.getNumberInstance().apply {
        minimumFractionDigits = 0
        maximumFractionDigits = 2
    }
    return stringResource(R.string.volume_liters, formatter.format(value))
}

@Composable
private fun relativeTime(epochSeconds: Long): String {
    val seconds = (Instant.now().epochSecond - epochSeconds).coerceAtLeast(0)
    return when {
        seconds < 60 -> stringResource(R.string.just_now)
        seconds < 3600 -> stringResource(R.string.minutes_ago, seconds / 60)
        seconds < 86400 -> stringResource(R.string.hours_ago, seconds / 3600)
        else -> stringResource(R.string.days_ago, seconds / 86400)
    }
}
